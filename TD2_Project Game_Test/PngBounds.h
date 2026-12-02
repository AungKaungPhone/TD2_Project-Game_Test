#pragma once

// ============================================================
//  PngBounds: find the part of a PNG image that is not transparent
//  PngBounds: PNG画像の中で、透明でない部分を見つける
//
//  Small sprites are often saved on a big empty canvas (a 20x20 cup on a 128x128 picture).
//  This finds the part that is really drawn, so the sprite can be cut out and rotated around its own center.
//  小さなスプライトが大きな空のキャンバスに保存されていることがある（128x128の中に20x20のカップなど）。
//  実際に絵がある部分を見つけて、切り出し、その中心で回転できるようにする。
// ============================================================
struct PngBounds {
	int imageW, imageH;   // size of the whole image / 画像全体の大きさ
	int x, y, w, h;       // the part that is not transparent / 透明でない部分
};

// Returns false if the file cannot be read (then use the whole image).
// 読めない場合は false を返す（その場合は画像全体を使う）。
bool GetPngOpaqueBounds(const char* path, PngBounds* out);
