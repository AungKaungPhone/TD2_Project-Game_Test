#include "PngBounds.h"
#include <fstream>
#include <iterator>
#include <vector>
#include <string.h>

// ============================================================
//  A small PNG reader (only to find the transparent border).
//  PNGを読む小さな処理（透明な余白を見つけるためだけに使う）。
//  Step 1: unpack the data (deflate).  Step 2: undo the row filters.  Step 3: look at the alpha.
//  手順1: データを展開する（deflate）。手順2: 行のフィルタを元に戻す。手順3: アルファ値を見る。
// ============================================================
namespace {

	// ---------------- Step 1: deflate (unpacking) / 展開 ----------------
	struct BitReader {
		const unsigned char* data;
		size_t size;
		size_t pos;
		unsigned long bitBuffer;
		int bitCount;
		bool error;
	};

	int GetBits(BitReader& s, int need) {
		unsigned long value = s.bitBuffer;
		while (s.bitCount < need) {
			if (s.pos >= s.size) {
				s.error = true;
				return 0;
			}
			value |= (unsigned long)s.data[s.pos++] << s.bitCount;
			s.bitCount += 8;
		}
		s.bitBuffer = value >> need;
		s.bitCount -= need;
		return (int)(value & ((1UL << need) - 1UL));
	}

	// A Huffman table: how many codes there are of each length, and the symbols in order.
	// ハフマン表: 各長さのコードの数と、シンボルの並び。
	struct Huffman {
		short count[16];
		short symbol[288];
	};

	// Returns 0 for a complete set of codes, a negative number if the codes are wrong.
	// コードが完全なら0、間違っていれば負の数を返す。
	int Construct(Huffman* h, const short* length, int n) {
		for (int len = 0; len <= 15; len++) h->count[len] = 0;
		for (int symbol = 0; symbol < n; symbol++) h->count[length[symbol]]++;
		if (h->count[0] == n) return 0;

		int left = 1;
		for (int len = 1; len <= 15; len++) {
			left <<= 1;
			left -= h->count[len];
			if (left < 0) return left;
		}

		short offsets[16];
		offsets[1] = 0;
		for (int len = 1; len < 15; len++) offsets[len + 1] = (short)(offsets[len] + h->count[len]);
		for (int symbol = 0; symbol < n; symbol++) {
			if (length[symbol] != 0) h->symbol[offsets[length[symbol]]++] = (short)symbol;
		}
		return left;
	}

	int Decode(BitReader& s, const Huffman* h) {
		int code = 0;
		int first = 0;
		int index = 0;
		for (int len = 1; len <= 15; len++) {
			code |= GetBits(s, 1);
			if (s.error) return -1;
			int count = h->count[len];
			if (code - count < first) return h->symbol[index + (code - first)];
			index += count;
			first += count;
			first <<= 1;
			code <<= 1;
		}
		return -1;
	}

	const short kLengthBase[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
	const short kLengthExtra[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
	const short kDistanceBase[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
	const short kDistanceExtra[30] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };

	bool InflateCodes(BitReader& s, std::vector<unsigned char>& out, const Huffman* lengthCode, const Huffman* distanceCode) {
		for (;;) {
			int symbol = Decode(s, lengthCode);
			if (symbol < 0) return false;

			if (symbol < 256) {
				out.push_back((unsigned char)symbol);   // a plain byte / そのままのバイト
			}
			else if (symbol == 256) {
				return true;                            // end of the block / ブロックの終わり
			}
			else {
				// Copy bytes that were already written. / すでに書いたバイトをコピーする。
				symbol -= 257;
				if (symbol >= 29) return false;
				int length = kLengthBase[symbol] + GetBits(s, kLengthExtra[symbol]);

				int distanceSymbol = Decode(s, distanceCode);
				if (distanceSymbol < 0 || distanceSymbol >= 30) return false;
				size_t distance = (size_t)(kDistanceBase[distanceSymbol] + GetBits(s, kDistanceExtra[distanceSymbol]));
				if (s.error || distance > out.size()) return false;

				size_t from = out.size() - distance;
				for (int i = 0; i < length; i++) {
					unsigned char value = out[from + (size_t)i];
					out.push_back(value);
				}
			}
		}
	}

	bool InflateFixed(BitReader& s, std::vector<unsigned char>& out) {
		short lengths[288];
		int symbol = 0;
		for (; symbol < 144; symbol++) lengths[symbol] = 8;
		for (; symbol < 256; symbol++) lengths[symbol] = 9;
		for (; symbol < 280; symbol++) lengths[symbol] = 7;
		for (; symbol < 288; symbol++) lengths[symbol] = 8;
		Huffman lengthCode;
		Construct(&lengthCode, lengths, 288);

		short distanceLengths[30];
		for (int i = 0; i < 30; i++) distanceLengths[i] = 5;
		Huffman distanceCode;
		Construct(&distanceCode, distanceLengths, 30);

		return InflateCodes(s, out, &lengthCode, &distanceCode);
	}

	bool InflateDynamic(BitReader& s, std::vector<unsigned char>& out) {
		static const short order[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };

		int lengthCount = GetBits(s, 5) + 257;
		int distanceCount = GetBits(s, 5) + 1;
		int codeCount = GetBits(s, 4) + 4;
		if (s.error || lengthCount > 286 || distanceCount > 30) return false;

		short lengths[320];
		for (int i = 0; i < 320; i++) lengths[i] = 0;
		for (int i = 0; i < codeCount; i++) lengths[order[i]] = (short)GetBits(s, 3);

		Huffman codeLengthCode;
		if (Construct(&codeLengthCode, lengths, 19) != 0) return false;

		// Read the code lengths of the literal/length and distance codes.
		// リテラル・長さ・距離のコードの長さを読む。
		int index = 0;
		while (index < lengthCount + distanceCount) {
			int symbol = Decode(s, &codeLengthCode);
			if (symbol < 0) return false;

			if (symbol < 16) {
				lengths[index++] = (short)symbol;
			}
			else {
				int previous = 0;
				int repeat = 0;
				if (symbol == 16) {
					if (index == 0) return false;
					previous = lengths[index - 1];
					repeat = 3 + GetBits(s, 2);
				}
				else if (symbol == 17) {
					repeat = 3 + GetBits(s, 3);
				}
				else {
					repeat = 11 + GetBits(s, 7);
				}
				if (s.error || index + repeat > lengthCount + distanceCount) return false;
				while (repeat-- > 0) lengths[index++] = (short)previous;
			}
		}
		if (lengths[256] == 0) return false;

		Huffman lengthCode;
		int error = Construct(&lengthCode, lengths, lengthCount);
		if (error < 0 || (error > 0 && lengthCount - lengthCode.count[0] != 1)) return false;

		Huffman distanceCode;
		error = Construct(&distanceCode, lengths + lengthCount, distanceCount);
		if (error < 0 || (error > 0 && distanceCount - distanceCode.count[0] != 1)) return false;

		return InflateCodes(s, out, &lengthCode, &distanceCode);
	}

	bool Inflate(const unsigned char* data, size_t size, std::vector<unsigned char>& out) {
		BitReader s;
		s.data = data;
		s.size = size;
		s.pos = 0;
		s.bitBuffer = 0;
		s.bitCount = 0;
		s.error = false;

		int last = 0;
		do {
			last = GetBits(s, 1);
			int type = GetBits(s, 2);
			if (s.error) return false;

			if (type == 0) {
				// Stored block: copied as it is. / 無圧縮ブロック: そのままコピーされている。
				s.bitBuffer = 0;
				s.bitCount = 0;
				if (s.pos + 4 > s.size) return false;
				size_t length = (size_t)s.data[s.pos] | ((size_t)s.data[s.pos + 1] << 8);
				s.pos += 4;
				if (s.pos + length > s.size) return false;
				out.insert(out.end(), s.data + s.pos, s.data + s.pos + length);
				s.pos += length;
			}
			else if (type == 1) {
				if (!InflateFixed(s, out)) return false;
			}
			else if (type == 2) {
				if (!InflateDynamic(s, out)) return false;
			}
			else {
				return false;
			}
		} while (last == 0);

		return true;
	}

	// ---------------- PNG file / PNGファイル ----------------
	unsigned int ReadU32(const unsigned char* p) {
		return ((unsigned int)p[0] << 24) | ((unsigned int)p[1] << 16) | ((unsigned int)p[2] << 8) | (unsigned int)p[3];
	}

	int PaethPredictor(int a, int b, int c) {
		int p = a + b - c;
		int pa = p > a ? p - a : a - p;
		int pb = p > b ? p - b : b - p;
		int pc = p > c ? p - c : c - p;
		if (pa <= pb && pa <= pc) return a;
		if (pb <= pc) return b;
		return c;
	}

} // namespace

bool GetPngOpaqueBounds(const char* path, PngBounds* out) {
	std::ifstream file(path, std::ios::binary);
	if (!file.good()) return false;
	std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

	static const unsigned char signature[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
	if (bytes.size() < 8 || memcmp(bytes.data(), signature, 8) != 0) return false;

	// ---- Read the chunks / チャンクを読む ----
	int width = 0;
	int height = 0;
	int bitDepth = 0;
	int colorType = 0;
	int interlace = 0;
	std::vector<unsigned char> compressed;   // all IDAT chunks joined / IDATチャンクをつなげたもの
	std::vector<unsigned char> transparency; // tRNS chunk / tRNSチャンク

	size_t pos = 8;
	while (pos + 12 <= bytes.size()) {
		size_t length = (size_t)ReadU32(&bytes[pos]);
		if (pos + 12 + length > bytes.size()) return false;
		const unsigned char* type = &bytes[pos + 4];
		const unsigned char* data = &bytes[pos + 8];

		if (memcmp(type, "IHDR", 4) == 0 && length >= 13) {
			width = (int)ReadU32(data);
			height = (int)ReadU32(data + 4);
			bitDepth = data[8];
			colorType = data[9];
			interlace = data[12];
		}
		else if (memcmp(type, "tRNS", 4) == 0) {
			transparency.assign(data, data + length);
		}
		else if (memcmp(type, "IDAT", 4) == 0) {
			compressed.insert(compressed.end(), data, data + length);
		}
		else if (memcmp(type, "IEND", 4) == 0) {
			break;
		}
		pos += 12 + length;
	}

	if (width <= 0 || height <= 0 || interlace != 0 || compressed.size() < 3) return false;
	if (bitDepth != 1 && bitDepth != 2 && bitDepth != 4 && bitDepth != 8 && bitDepth != 16) return false;

	int channels = 0;
	if (colorType == 0) channels = 1;        // gray / グレー
	else if (colorType == 2) channels = 3;   // RGB
	else if (colorType == 3) channels = 1;   // palette / パレット
	else if (colorType == 4) channels = 2;   // gray + alpha
	else if (colorType == 6) channels = 4;   // RGBA
	else return false;

	// ---- Step 1: unpack (the first 2 bytes are the zlib header) / 展開（先頭2バイトはzlibヘッダー）----
	std::vector<unsigned char> raw;
	if (!Inflate(compressed.data() + 2, compressed.size() - 2, raw)) return false;

	// ---- Step 2: undo the row filters / 行のフィルタを元に戻す ----
	int bitsPerPixel = channels * bitDepth;
	int bytesPerPixel = (bitsPerPixel + 7) / 8;
	size_t rowBytes = ((size_t)width * (size_t)bitsPerPixel + 7) / 8;
	if (raw.size() < (rowBytes + 1) * (size_t)height) return false;

	std::vector<unsigned char> image(rowBytes * (size_t)height);
	for (int y = 0; y < height; y++) {
		int filter = raw[(rowBytes + 1) * (size_t)y];
		const unsigned char* src = &raw[(rowBytes + 1) * (size_t)y + 1];
		unsigned char* dst = &image[rowBytes * (size_t)y];
		const unsigned char* up = (y > 0) ? &image[rowBytes * (size_t)(y - 1)] : nullptr;

		for (size_t i = 0; i < rowBytes; i++) {
			int left = (i >= (size_t)bytesPerPixel) ? dst[i - (size_t)bytesPerPixel] : 0;
			int above = (up != nullptr) ? up[i] : 0;
			int upLeft = (up != nullptr && i >= (size_t)bytesPerPixel) ? up[i - (size_t)bytesPerPixel] : 0;

			int value = src[i];
			if (filter == 1) value += left;
			else if (filter == 2) value += above;
			else if (filter == 3) value += (left + above) / 2;
			else if (filter == 4) value += PaethPredictor(left, above, upLeft);
			else if (filter != 0) return false;
			dst[i] = (unsigned char)(value & 255);
		}
	}

	// ---- Step 3: find the pixels that are not transparent / 透明でないピクセルを探す ----
	int minX = width;
	int minY = height;
	int maxX = -1;
	int maxY = -1;

	for (int y = 0; y < height; y++) {
		const unsigned char* row = &image[rowBytes * (size_t)y];
		for (int x = 0; x < width; x++) {
			int alpha = 255;   // images without alpha are fully visible / アルファがない画像はすべて見える

			if (colorType == 6) {
				alpha = (bitDepth == 8) ? row[x * 4 + 3] : row[x * 8 + 6];
			}
			else if (colorType == 4) {
				alpha = (bitDepth == 8) ? row[x * 2 + 1] : row[x * 4 + 2];
			}
			else if (colorType == 3) {
				size_t bit = (size_t)x * (size_t)bitDepth;
				int shift = 8 - bitDepth - (int)(bit % 8);
				int index = (row[bit / 8] >> shift) & ((1 << bitDepth) - 1);
				if ((size_t)index < transparency.size()) alpha = transparency[(size_t)index];
			}

			if (alpha > 0) {
				if (x < minX) minX = x;
				if (x > maxX) maxX = x;
				if (y < minY) minY = y;
				if (y > maxY) maxY = y;
			}
		}
	}

	out->imageW = width;
	out->imageH = height;
	if (maxX < 0) {
		// Completely transparent: use the whole image. / 完全に透明: 画像全体を使う。
		out->x = 0;
		out->y = 0;
		out->w = width;
		out->h = height;
	}
	else {
		out->x = minX;
		out->y = minY;
		out->w = maxX - minX + 1;
		out->h = maxY - minY + 1;
	}
	return true;
}