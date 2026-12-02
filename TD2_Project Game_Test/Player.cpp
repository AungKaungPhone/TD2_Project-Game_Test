#include "Player.h"
#include <Novice.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <fstream>
#include <string>
#include <vector>
#include "PngBounds.h"

// ============================================================
//  Tuning values / 調整用の数値
// ============================================================
namespace {
	const float kScreenW = 1920.0f;

	// ---- Throwing coffee / コーヒー投げ ----
	// The mug flies in an arc and reaches the boss after this many frames.
	// カップは放物線を描いて飛び、このフレーム数でボスに届く。
	const int kShotFlightFrames = 28;
	const float kShotGravity = 0.45f;
	// Settings of the 3 mugs / cans: coffeeCap1, coffeeCap2 and Beer.
	// 3種類のカップと缶の設定: コーヒー1、コーヒー2、ビール。
	const int kShotDamage[5] = { 20, 20, 35, 25, 30 };       // damage to the boss / ボスへのダメージ
	const float kShotHitSize[5] = { 28.0f, 28.0f, 48.0f, 34.0f, 34.0f };   // hit box size / 当たり判定の大きさ
	// Used only if an image cannot be read: the size of the picture in its top-left corner.
	// 画像を読めなかった場合だけ使う: 画像の左上にある絵の大きさ。
	const int kShotSrcSize[5] = { 20, 20, 64, 40, 30 };
	// Size on screen of the LONGEST side of the picture. The empty border around it is cut off automatically.
	// 画面上での絵の「長い辺」の大きさ。絵の周りの透明な余白は自動で切り取られる。
	const float kShotDrawSize[5] = { 40.0f, 40.0f, 64.0f, 64.0f, 60.0f };
	// How likely each one is to be thrown. Equal numbers = equal chance (the same for all 5).
	// For example { 4, 4, 2 } makes the beer half as common as each coffee.
	// それぞれが投げられる確率の重み。同じ数字なら同じ確率（1/3ずつ）。
	// 例えば { 4, 4, 2 } にすると、ビールはコーヒーの半分の出やすさになる。
	const int kShotWeight[5] = { 1, 1, 1, 1, 1 };            // coffeeCap1, coffeeCap2, Beer, Lipo, Ukon / コーヒー1、コーヒー2、ビール、リポ、ウコン
	const float kHandOffsetX = 40.0f;              // where the mug starts, from the player's center / カップが出る位置（プレイヤー中心から）
	const float kHandOffsetY = 30.0f;

	// The throw sprites face right. Set to false if your throw art faces left.
	// 投げのスプライトは右向き。絵が左向きなら false にする。
	const bool kThrowArtFacesRight = true;

	// ---- Shadow on the floor / 床の影 ----
	const float kShadowW = 40.0f;
	const float kShadowH = 10.0f;
	const float kShadowFadeHeight = 600.0f;   // shadow is smallest at this height / この高さで影が最小
	const float kShadowMinScale = 0.4f;
	const unsigned int kColorShadow = 0x000000A0;

	// ---- Placeholder colors (used until the images are loaded) / 仮の色 ----
	const unsigned int kColorPlayer = 0x00FF00FF;
	const unsigned int kColorShot = 0x8B5A2BFF;

	// ---- HP bar (bottom left) / HPバー(左下) ----
	const int kHpBarX = 40;
	const int kHpBarY = 1130;
	const int kHpBarW = 500;
	const int kHpBarH = 28;
	const int kHpBarBorder = 3;
	const unsigned int kColorHpFrame = 0xFFFFFFFF;
	const unsigned int kColorHpBack = 0x202020FF;
	const unsigned int kColorHpGreen = 0x00C800FF;   // green HP / 緑のHP

	// ---- Charges (shown at the bottom of the screen) / チャージ（画面の下に表示）----
	const int kRechargeFrames = 75;          // frames to get ONE charge back (60 = 1 second) / チャージ1つが回復するまでのフレーム数（60 = 1秒）
	const int kThrowCooldownFrames = 28;     // wait after a throw before the next one can start (60 = 1 second) / 投げた後、次の投げを始められるまでの待ち時間（60 = 1秒）
	const int kNoChargeFlashFrames = 20;     // red flash when there are no charges / チャージがない時の赤い点滅の長さ
	const int kChargeX = 700;                // left edge of the first slot / 最初のスロットの左端
	const int kChargeY = 1100;               // top edge of the slots / スロットの上端
	const int kChargeSlot = 64;              // size of one slot / スロット1つの大きさ
	const int kChargeGap = 14;               // space between the slots / スロットの間隔
	const int kChargeBorder = 3;
	const float kChargeIconSize = 48.0f;     // size of the picture inside a slot (its longest side) / スロット内の絵の大きさ（長い辺）
	const unsigned int kColorChargeFrame = 0xFFFFFFFF;
	const unsigned int kColorChargeEmpty = 0xFF3030FF;   // frame color when out of charges / チャージ切れの時の枠の色
	const unsigned int kColorChargeBack = 0x202020FF;
	const unsigned int kColorChargeFill = 0x4A90D9A0;    // the slot that is filling up / 溜まっていくスロット

	// Pick what a new charge will throw, using the weights above. / 上の重みに従って、新しいチャージが投げるものを選ぶ。
	int PickShotType() {
		const int count = (int)(sizeof(kShotWeight) / sizeof(kShotWeight[0]));
		int totalWeight = 0;
		for (int i = 0; i < count; i++) totalWeight += kShotWeight[i];
		int roll = rand() % totalWeight;
		for (int i = 0; i < count; i++) {
			if (roll < kShotWeight[i]) return i;
			roll -= kShotWeight[i];
		}
		return count - 1;
	}
	// Draw a part of an image (srcX, srcY, srcW, srcH) stretched to w x h and rotated around its center.
	// 画像の一部（srcX, srcY, srcW, srcH）を w x h に拡大縮小し、中心を軸に回転させて描画する。
	// If the image is not loaded, a colored box of the hit box size is drawn instead.
	// 画像がない場合は、代わりに当たり判定サイズの色付き四角形を描画する。
	void DrawSpriteRotated(int tex, int srcX, int srcY, int srcW, int srcH,
		float cx, float cy, float w, float h, float angle,
		float hitW, float hitH, unsigned int fallbackColor) {
		if (tex < 0) {
			Novice::DrawBox((int)(cx - hitW * 0.5f), (int)(cy - hitH * 0.5f), (int)hitW, (int)hitH,
				angle, fallbackColor, kFillModeSolid);
			return;
		}
		float c = cosf(angle);
		float s = sinf(angle);
		float hw = w * 0.5f;
		float hh = h * 0.5f;
		float px[4] = { -hw,  hw, -hw, hw };   // left-top, right-top, left-bottom, right-bottom / 左上、右上、左下、右下
		float py[4] = { -hh, -hh,  hh, hh };
		int x[4];
		int y[4];
		for (int i = 0; i < 4; i++) {
			x[i] = (int)(cx + px[i] * c - py[i] * s);
			y[i] = (int)(cy + px[i] * s + py[i] * c);
		}
		Novice::DrawQuad(x[0], y[0], x[1], y[1], x[2], y[2], x[3], y[3],
			srcX, srcY, srcW, srcH, tex, 0xFFFFFFFF);
	}

	// Does the file exist? Loading a missing image can crash, so we check first.
	// ファイルがあるか調べる。存在しない画像を読み込むと落ちることがあるので、先に確認する。
	bool FileExists(const char* path) {
		std::ifstream file(path, std::ios::binary);
		return file.good();
	}

	// Load an image only if the file exists, otherwise -1.
	// ファイルがあるときだけ画像を読み込む。なければ -1。
	int LoadIfExists(const char* path) {
		if (!FileExists(path)) return -1;
		return Novice::LoadTexture(path);
	}

	// ---- Warning list: images that were not found / 見つからなかった画像の一覧 ----
	// It is shown on the screen while something is missing. Set to false when everything loads.
	// 見つからない画像がある間、画面に表示される。すべて読み込めたら false にする。
	const bool kShowMissingFileWarning = true;
	std::vector<std::string> g_missingFiles;

	void NoteMissing(const char* path) {
		g_missingFiles.push_back(path);
	}

	// ---- Folders to look in / 画像を探すフォルダ ----
	// For each picture set, the FIRST pattern whose first file exists decides the folder.
	// If your files are somewhere else, add a pattern to the list. (%d = the frame number 1, 2, 3 ...)
	// 画像のセットごとに、最初のファイルが見つかった最初のパターンのフォルダが使われる。
	// 画像が別の場所にある場合は、リストにパターンを追加する。（%d = コマの番号 1, 2, 3 ...）
	const char* const kRunLeftPatterns[] = {
		"./Resources/Boss/playerRun/left/playerRunLeft%d.png",   // your current folder / 現在のフォルダ
		"./Resources/player/playerRun/left/playerRunLeft%d.png",
		"./Resources/Boss/player/playerRun/left/playerRunLeft%d.png",
		"./Resources/Boss/playerRun/playerRunLeft%d.png",
		"./Resources/Boss/player/playerRunLeft%d.png",
	};
	const char* const kRunRightPatterns[] = {
		"./Resources/Boss/playerRun/right/playerRun%d.png",   // your current folder / 現在のフォルダ
		"./Resources/Boss/playerRun/right/playerRunRight%d.png",
		"./Resources/player/playerRun/right/playerRunRight%d.png",
		"./Resources/Boss/player/playerRun/right/playerRunRight%d.png",
		"./Resources/Boss/playerRun/playerRunRight%d.png",
		"./Resources/Boss/player/playerRunRight%d.png",
	};
	const char* const kThrowPatterns[] = {
		"./Resources/Boss/player/playerThrow/playerThrow%d.png",   // your current folder / 現在のフォルダ
		"./Resources/player/playerThrow/playerThrow%d.png",
		"./Resources/Boss/playerThrow/playerThrow%d.png",
		"./Resources/Boss/player/playerThrow%d.png",
	};
	const int kRunLeftPatternCount = (int)(sizeof(kRunLeftPatterns) / sizeof(kRunLeftPatterns[0]));
	const int kRunRightPatternCount = (int)(sizeof(kRunRightPatterns) / sizeof(kRunRightPatterns[0]));
	const int kThrowPatternCount = (int)(sizeof(kThrowPatterns) / sizeof(kThrowPatterns[0]));

	// The 3 thrown pictures: coffeeCap1, coffeeCap2, Beer. The first file that exists is used.
	// 投げる3種類の画像: コーヒー1、コーヒー2、ビール。最初に見つかったファイルを使う。
	const int kShotPathCount = 2;
	const char* const kShotPaths[5][2] = {
		{ "./Resources/Boss/coffeeCap1.png", "./Resources/coffeeCap1.png" },
		{ "./Resources/Boss/coffeeCap2.png", "./Resources/coffeeCap2.png" },
		{ "./Resources/Boss/Beer.png",       "./Resources/Beer.png" },
		{ "./Resources/Boss/Lipo.png",       "./Resources/Lipo.png" },
		{ "./Resources/Boss/Ukon.png",       "./Resources/Ukon.png" },
	};

	// Load numbered frames (1, 2, 3 ...) from the first pattern that has frame 1.
	// 最初のコマがあるパターンから、番号つきのコマ（1, 2, 3 ...）を読み込む。
	void LoadFrameSet(const char* const* patterns, int patternCount, int frames, int* outTex) {
		char path[256];

		for (int p = 0; p < patternCount; p++) {
			snprintf(path, sizeof(path), patterns[p], 1);
			if (!FileExists(path)) continue;

			for (int i = 0; i < frames; i++) {
				snprintf(path, sizeof(path), patterns[p], i + 1);
				outTex[i] = LoadIfExists(path);
				if (outTex[i] < 0) NoteMissing(path);
			}
			return;
		}

		// Not found anywhere: note the main place where the pictures should be.
		// どこにもない: 画像があるべき主な場所を記録する。
		snprintf(path, sizeof(path), patterns[0], 1);
		NoteMissing(path);
	}

	// Load one picture from the first folder that has it. Returns the texture or -1.
	// 最初に見つかったフォルダから画像を1枚読み込む。テクスチャまたは -1 を返す。
	int LoadFromFolders(const char* const* paths, int count, char* foundPath, int foundPathSize) {
		for (int i = 0; i < count; i++) {
			if (FileExists(paths[i])) {
				snprintf(foundPath, (size_t)foundPathSize, "%s", paths[i]);
				return Novice::LoadTexture(paths[i]);
			}
		}
		NoteMissing(paths[0]);
		foundPath[0] = '\0';
		return -1;
	}

	// The picture of frame "index", or the nearest frame that was loaded (-1 if none was).
	// 「index」番目のコマ。なければ、読み込めている一番近いコマ（1つもなければ -1）。
	int PickLoaded(const int* tex, int count, int index) {
		if (index >= count) index = count - 1;
		if (index < 0) index = 0;
		if (tex[index] >= 0) return tex[index];
		for (int i = index - 1; i >= 0; i--) {
			if (tex[i] >= 0) return tex[i];
		}
		for (int i = index + 1; i < count; i++) {
			if (tex[i] >= 0) return tex[i];
		}
		return -1;
	}

	// ---- Idle animation files / 立ちアニメのファイル ----
	// The code looks for numbered files (playerIdleL1.png ... playerIdleL4.png) first.
	// If there are none, it uses ONE image with all the frames side by side (playerIdleL.png).
	// If your files are named differently, add the pattern to these lists.
	// まず番号つきのファイル（playerIdleL1.png 〜 playerIdleL4.png）を探す。
	// なければ、全コマが横に並んだ1枚の画像（playerIdleL.png）を使う。
	// ファイル名が違う場合は、このリストにパターンを追加する。
	const char* const kIdlePatternsLeft[] = {
		"./Resources/Boss/playerIdle/playerIdleL%d.png",
		"./Resources/Boss/playerIdle/playerIdleL_%d.png",
		"./Resources/Boss/playerIdle/playerIdleL%02d.png",
	};
	const char* const kIdlePatternsRight[] = {
		"./Resources/Boss/playerIdle/playerIdleR%d.png",
		"./Resources/Boss/playerIdle/playerIdleR_%d.png",
		"./Resources/Boss/playerIdle/playerIdleR%02d.png",
	};
	const int kIdlePatternCount = 3;
	const char* const kIdleSingleLeft = "./Resources/Boss/playerIdle/playerIdleL.png";
	const char* const kIdleSingleRight = "./Resources/Boss/playerIdle/playerIdleR.png";

	// ---- Defeat animation files (128 x 128, up to 8 frames, each side) / やられアニメのファイル ----
	// Numbered files (playerDefeatL1.png ...) or ONE image with the frames side by side (playerDefeatL.png).
	// 番号つきのファイル、または全コマが横に並んだ1枚の画像（playerDefeatL.png）。
	const char* const kDefeatPatternsLeft[] = {
		"./Resources/Boss/playerDefeat/playerDefeatL%d.png",
		"./Resources/Boss/playerDefeat/playerDefeatL_%d.png",
		"./Resources/Boss/playerDefeat/playerDefeatL%02d.png",
	};
	const char* const kDefeatPatternsRight[] = {
		"./Resources/Boss/playerDefeat/playerDefeatR%d.png",
		"./Resources/Boss/playerDefeat/playerDefeatR_%d.png",
		"./Resources/Boss/playerDefeat/playerDefeatR%02d.png",
	};
	const int kDefeatPatternCount = 3;
	const char* const kDefeatSingleLeft = "./Resources/Boss/playerDefeat/playerDefeatL.png";
	const char* const kDefeatSingleRight = "./Resources/Boss/playerDefeat/playerDefeatR.png";

	// Load the defeat frames of one side. Returns how many frames there are (0 = none found).
	// *isSheet becomes true if they are ONE image with the frames side by side.
	// 片側のやられアニメを読み込む。コマ数を返す（0 = 見つからない）。横並びの1枚の画像なら *isSheet が true になる。
	int LoadDefeatFrames(const char* const* patterns, const char* single, int* outTex, int frames, bool* isSheet) {
		char path[256];
		*isSheet = false;

		// 1) Separate numbered files / 番号つきの別々のファイル
		for (int p = 0; p < kDefeatPatternCount; p++) {
			snprintf(path, sizeof(path), patterns[p], 1);
			if (!FileExists(path)) continue;

			int count = 0;
			for (int i = 0; i < frames; i++) {
				snprintf(path, sizeof(path), patterns[p], i + 1);
				outTex[i] = LoadIfExists(path);
				if (outTex[i] >= 0 && count == i) count = i + 1;   // frames in a row from the first / 最初から連続したコマ
			}
			return count;
		}

		// 2) One image with the frames side by side (the number of frames = width / 128) / 横並びの1枚の画像（コマ数 = 幅 / 128）
		int tex = LoadIfExists(single);
		if (tex < 0) {
			snprintf(path, sizeof(path), patterns[0], 1);
			NoteMissing(path);
			return 0;
		}
		int count = 1;
		PngBounds bounds = {};
		if (GetPngOpaqueBounds(single, &bounds) && bounds.imageW >= 128 * 2) count = bounds.imageW / 128;
		if (count > frames) count = frames;
		for (int i = 0; i < count; i++) outTex[i] = tex;
		*isSheet = (count > 1);
		return count;
	}

	// Load the idle frames of one side. Returns true if they are ONE image with the frames side by side.
	// 片側の立ちアニメを読み込む。全コマが横に並んだ1枚の画像ならtrueを返す。
	bool LoadIdleFrames(const char* const* patterns, const char* single, int* outTex, int frames) {
		char path[256];

		// 1) Separate numbered files / 番号つきの別々のファイル
		for (int p = 0; p < kIdlePatternCount; p++) {
			snprintf(path, sizeof(path), patterns[p], 1);
			if (!FileExists(path)) continue;

			for (int i = 0; i < frames; i++) {
				snprintf(path, sizeof(path), patterns[p], i + 1);
				outTex[i] = LoadIfExists(path);
			}
			return false;
		}

		// 2) One image with all the frames side by side / 全コマが横に並んだ1枚の画像
		int tex = LoadIfExists(single);
		for (int i = 0; i < frames; i++) outTex[i] = tex;
		if (tex < 0) {
			snprintf(path, sizeof(path), patterns[0], 1);
			NoteMissing(path);
		}
		return tex >= 0;
	}
}

Player::Player() {
	for (int i = 0; i < kAnimFrames; i++) {
		texRunLeft_[i] = -1;
		texRunRight_[i] = -1;
		texThrow_[i] = -1;
	}
	for (int i = 0; i < kIdleFrames; i++) {
		texIdleLeft_[i] = -1;
		texIdleRight_[i] = -1;
	}
	idleSheet_[0] = false;
	idleSheet_[1] = false;
	for (int i = 0; i < kDefeatFrames; i++) {
		texDefeatLeft_[i] = -1;
		texDefeatRight_[i] = -1;
	}
	defeatSheet_[0] = false;
	defeatSheet_[1] = false;
	defeatCount_[0] = 0;
	defeatCount_[1] = 0;
	for (int i = 0; i < kShotTypes; i++) {
		texShot_[i] = -1;
		shotSrc_[i][0] = 0;
		shotSrc_[i][1] = 0;
		shotSrc_[i][2] = kShotSrcSize[i];
		shotSrc_[i][3] = kShotSrcSize[i];
	}

	// Start with all charges full. / チャージが満タンの状態で開始
	charges_ = kMaxCharges;
	for (int i = 0; i < kMaxCharges; i++) chargeType_[i] = PickShotType();
	// start standing on the floor / 床の上に立った状態で開始
	y_ = groundY_ - h_ * 0.5f;
}

// ------------------------------------------------------------------
// Load the animation frames. The files are numbered 1 to 8.
// アニメーションの画像を読み込む。ファイル名の番号は 1 〜 8。
// Change the folders here if your files are somewhere else.
// 画像の場所が違う場合は、ここのフォルダを変更する。
// ------------------------------------------------------------------
void Player::LoadResources() {
	g_missingFiles.clear();

	// Run and throw animations: numbered files 1 to 8 / 走りと投げのアニメ: 番号 1 〜 8 のファイル
	LoadFrameSet(kRunLeftPatterns, kRunLeftPatternCount, kAnimFrames, texRunLeft_);
	LoadFrameSet(kRunRightPatterns, kRunRightPatternCount, kAnimFrames, texRunRight_);
	LoadFrameSet(kThrowPatterns, kThrowPatternCount, kAnimFrames, texThrow_);

	// Idle animation, 4 frames for each side (128 x 128) / 立ちアニメ、左右それぞれ4コマ（128 x 128）
	idleSheet_[0] = LoadIdleFrames(kIdlePatternsLeft, kIdleSingleLeft, texIdleLeft_, kIdleFrames);
	idleSheet_[1] = LoadIdleFrames(kIdlePatternsRight, kIdleSingleRight, texIdleRight_, kIdleFrames);

	// Defeat animation, up to 8 frames for each side (128 x 128) / やられアニメ、左右それぞれ最大8コマ（128 x 128）
	defeatCount_[0] = LoadDefeatFrames(kDefeatPatternsLeft, kDefeatSingleLeft, texDefeatLeft_, kDefeatFrames, &defeatSheet_[0]);
	defeatCount_[1] = LoadDefeatFrames(kDefeatPatternsRight, kDefeatSingleRight, texDefeatRight_, kDefeatFrames, &defeatSheet_[1]);

	// The 3 things he throws: two coffee mugs and the beer.
	// 投げる3種類: コーヒーカップ2つとビール。
	// The picture may be small on a big transparent canvas, so find the part that is really drawn.
	// 絵が大きな透明キャンバスの中の小さな部分にあることがあるので、実際に絵がある部分を探す。
	char path[256];
	for (int i = 0; i < kShotTypes; i++) {
		texShot_[i] = LoadFromFolders(kShotPaths[i], kShotPathCount, path, sizeof(path));

		PngBounds bounds;
		if (texShot_[i] >= 0 && GetPngOpaqueBounds(path, &bounds)) {
			shotSrc_[i][0] = bounds.x;
			shotSrc_[i][1] = bounds.y;
			shotSrc_[i][2] = bounds.w;
			shotSrc_[i][3] = bounds.h;
		}
	}
}

// Start over: full HP, back on the floor, no mugs in the air. The loaded images are kept.
// やり直し: HPを全回復して床の上に戻し、飛んでいるカップを消す。読み込んだ画像はそのまま使う。
void Player::Reset() {
	Player fresh;
	for (int i = 0; i < kAnimFrames; i++) {
		fresh.texRunLeft_[i] = texRunLeft_[i];
		fresh.texRunRight_[i] = texRunRight_[i];
		fresh.texThrow_[i] = texThrow_[i];
	}
	for (int i = 0; i < kIdleFrames; i++) {
		fresh.texIdleLeft_[i] = texIdleLeft_[i];
		fresh.texIdleRight_[i] = texIdleRight_[i];
	}
	fresh.idleSheet_[0] = idleSheet_[0];
	fresh.idleSheet_[1] = idleSheet_[1];
	for (int i = 0; i < kDefeatFrames; i++) {
		fresh.texDefeatLeft_[i] = texDefeatLeft_[i];
		fresh.texDefeatRight_[i] = texDefeatRight_[i];
	}
	for (int s = 0; s < 2; s++) {
		fresh.defeatSheet_[s] = defeatSheet_[s];
		fresh.defeatCount_[s] = defeatCount_[s];
	}
	for (int i = 0; i < kShotTypes; i++) {
		fresh.texShot_[i] = texShot_[i];
		for (int k = 0; k < 4; k++) fresh.shotSrc_[i][k] = shotSrc_[i][k];
	}
	fresh.SetGroundY(groundY_);
	*this = fresh;
}

// ============================================================
//  Update: every frame / 更新: 毎フレーム
// ============================================================
void Player::Update(const char* keys, const char* preKeys) {
	idleTimer_++;
	if (invincibleTimer_ > 0) invincibleTimer_--;

	// A defeated player cannot act, but still falls to the floor.
	// 倒されたプレイヤーは動けないが、床までは落ちる。
	if (!IsDead()) {
		UpdateCharges();
		HandleMove(keys);
		HandleJump(keys, preKeys);
		HandleThrow(keys);
	}
	else {
		moving_ = false;
		throwTimer_ = -1;
		invincibleTimer_ = 0;   // no blinking: the defeat animation is always visible / 点滅しない（やられアニメを常に見せる）
		defeatTimer_++;
	}
	ApplyGravity();
	HandleLanding();
	UpdateShots();   // mugs keep flying even after the player is defeated / やられた後もカップは飛び続ける
}

// ---- Take damage from a boss attack / ボスの攻撃でダメージを受ける ----
void Player::TakeDamage(int damage) {
	if (IsDead() || IsInvincible()) return;

	hp_ -= damage;
	if (hp_ < 0) hp_ = 0;
	invincibleTimer_ = kInvincibleFrames;   // invincible for a moment / しばらく無敵
}

// ---- Run left / right (A D or arrow keys) / 左右移動(A D または矢印キー) ----
void Player::HandleMove(const char* keys) {
	float move = 0.0f;
	if (keys[DIK_A] != 0 || keys[DIK_LEFT] != 0)  move -= 1.0f;
	if (keys[DIK_D] != 0 || keys[DIK_RIGHT] != 0) move += 1.0f;
	x_ += move * speed_;

	moving_ = (move != 0.0f);
	if (moving_) {
		runTimer_++;
		// While throwing, the player keeps facing the boss.
		// 投げている間は、ずっとボスの方を向く。
		if (throwTimer_ < 0) facing_ = (move > 0.0f) ? 1 : -1;
	}
	else {
		runTimer_ = 0;
	}

	// keep inside the screen / 画面の外に出ない
	float halfW = w_ * 0.5f;
	if (x_ < halfW) x_ = halfW;
	if (x_ > kScreenW - halfW) x_ = kScreenW - halfW;
}

// ---- Jump (Space or W): hold = higher, tap = short hop ----
// ---- ジャンプ(Space または W): 長押しで高く、ちょん押しで低く ----
void Player::HandleJump(const char* keys, const char* preKeys) {
	bool jumpPressed =
		(preKeys[DIK_SPACE] == 0 && keys[DIK_SPACE] != 0) ||
		(preKeys[DIK_W] == 0 && keys[DIK_W] != 0);
	bool jumpHeld = keys[DIK_SPACE] != 0 || keys[DIK_W] != 0;

	// start a jump / ジャンプ開始
	if (jumpPressed && jumpsUsed_ < maxJumps_) {
		velY_ = -jumpPower_;   // up is negative Y / 上はマイナス
		jumpsUsed_++;
		onGround_ = false;
	}

	// let go early = shorter jump / 早くボタンを離すと低いジャンプ
	if (!jumpHeld && velY_ < -cutVelocity_) {
		velY_ = -cutVelocity_;
	}
}

// ---- Throw coffee (hold N to keep throwing) / コーヒーを投げる（Nを押し続けると連続で投げる）----
void Player::HandleThrow(const char* keys) {
	// Not throwing: start a throw when N is held. Turn to face the boss.
	// 投げていない時: Nを押していれば投げ始める。ボスの方を向く。
	if (throwTimer_ < 0) {
		// Wait for the cooldown after the last throw, so N cannot be mashed. / 前の投げの後はクールダウンが終わるまで待つ（Nの連打を防ぐ）。
		if (throwCooldown_ > 0) {
			throwCooldown_--;
			return;
		}
		if (keys[DIK_N] != 0) {
			if (charges_ > 0) {
				// Use the first charge: it decides what is thrown. / 先頭のチャージを使う: それが投げるものを決める。
				pendingType_ = chargeType_[0];
				for (int i = 0; i < kMaxCharges - 1; i++) chargeType_[i] = chargeType_[i + 1];
				charges_--;

				throwTimer_ = 0;
				facing_ = (aimX_ >= x_) ? 1 : -1;
			}
			else {
				noChargeFlash_ = kNoChargeFlashFrames;   // no charges: flash the slots red / チャージなし: スロットを赤く点滅
			}
		}
		return;
	}

	throwTimer_++;

	// The mug leaves the hand at the release frame. / 手を離れるコマでカップを出す。
	if (throwTimer_ == kThrowReleaseFrame * kThrowFrameSpeed) {
		SpawnShot();
	}

	// The throw animation is over. / 投げアニメが終わった。
	if (throwTimer_ >= kAnimFrames * kThrowFrameSpeed) {
		throwTimer_ = -1;
		throwCooldown_ = kThrowCooldownFrames;   // start the cooldown / クールダウン開始
	}
}

// Throw a mug at the boss in an arc, so it reaches him after kShotFlightFrames frames.
// ボスに向かって放物線で投げる。kShotFlightFrames フレーム後にボスに届く。
void Player::SpawnShot() {
	float startX = x_ + (float)facing_ * kHandOffsetX;
	float startY = y_ - kHandOffsetY;

	float dx = aimX_ - startX;
	float dy = aimY_ - startY;
	float t = (float)kShotFlightFrames;

	// Start speed that lands exactly on the target after t frames (gravity is added every frame).
	// t フレーム後にちょうど目標に届く初速（重力は毎フレーム加わる）。
	Shot shot;
	shot.x = startX;
	shot.y = startY;
	shot.vx = dx / t;
	shot.vy = (dy - kShotGravity * t * (t + 1.0f) * 0.5f) / t;
	// The type was decided by the charge that was used (see HandleThrow).
	// 種類は、使ったチャージで決まっている（HandleThrow を参照）。
	shot.type = pendingType_;
	shot.w = kShotHitSize[shot.type];
	shot.h = kShotHitSize[shot.type];
	shot.angle = 0.0f;
	shot.spin = (rand() % 2 == 0) ? 0.3f : -0.3f;
	shot.damage = kShotDamage[shot.type];
	shot.alive = true;
	shots_.push_back(shot);
	threwShot_ = true;   // for the throw sound / 投げる音のため
}

void Player::UpdateShots() {
	for (auto& shot : shots_) {
		shot.vy += kShotGravity;
		shot.x += shot.vx;
		shot.y += shot.vy;
		shot.angle += shot.spin;

		if (shot.y > 1300.0f || shot.x < -100.0f || shot.x > kScreenW + 100.0f || shot.y < -400.0f) {
			shot.alive = false;
		}
	}

	// Remove the mugs that are finished / 役目を終えたカップを削除
	for (size_t i = 0; i < shots_.size();) {
		if (!shots_[i].alive) shots_.erase(shots_.begin() + (long)i);
		else i++;
	}
}

// ---- Charges come back over time, one at a time ----
// ---- チャージは時間がたつと、1つずつ回復する ----
void Player::UpdateCharges() {
	if (noChargeFlash_ > 0) noChargeFlash_--;

	if (charges_ >= kMaxCharges) {
		rechargeTimer_ = 0;
		return;
	}

	rechargeTimer_++;
	if (rechargeTimer_ >= kRechargeFrames) {
		chargeType_[charges_] = PickShotType();   // the new charge is added at the end / 新しいチャージは最後に追加される
		charges_++;
		rechargeTimer_ = 0;
	}
}
// ---- Gravity / 重力 ----
void Player::ApplyGravity() {
	velY_ += gravity_;
	if (velY_ > maxFallSpeed_) velY_ = maxFallSpeed_;
	y_ += velY_;
}

// ---- Landing on the floor / 床に着地 ----
void Player::HandleLanding() {
	float feetY = y_ + h_ * 0.5f;

	if (feetY >= groundY_) {
		y_ = groundY_ - h_ * 0.5f;
		velY_ = 0.0f;
		onGround_ = true;
		jumpsUsed_ = 0;   // can jump again / またジャンプできる
	}
	else {
		onGround_ = false;
	}
}

// ============================================================
//  Draw / 描画
// ============================================================
void Player::Draw() {
	DrawShadow();

	// Blink while invincible (skip drawing every few frames).
	// 無敵の間は点滅させる(数フレームおきに描画しない)。
	bool hidden = !IsDead() && invincibleTimer_ > 0 && (invincibleTimer_ / 4) % 2 == 0;
	if (!hidden) DrawPlayer();

	DrawShots();
	DrawHpBar();
	DrawCharges();
	DrawMissingFileWarning();
}

// Pick the picture: throwing > jumping > running > standing.
// 絵を選ぶ: 投げ > ジャンプ > 走り > 立ち。
void Player::DrawPlayer() {
	int tex = -1;
	int srcX = 0;        // where the picture starts inside the image (for the side-by-side idle image) / 画像の中での絵の開始位置（横並びの立ち画像用）
	bool flip = false;   // mirror the picture left-right / 左右反転するか

	const int side = (facing_ == 1) ? 1 : 0;                       // 1 = facing right, 0 = facing left / 1 = 右向き、0 = 左向き
	const int* runTex = (side == 1) ? texRunRight_ : texRunLeft_;
	const int* idleTex = (side == 1) ? texIdleRight_ : texIdleLeft_;
	const int idleFrame = (idleTimer_ / kIdleFrameSpeed) % kIdleFrames;

	if (IsDead() && defeatCount_[side] > 0) {
		// Defeated: play the defeat animation once and stay on the last frame.
		// やられた: やられアニメを1回再生し、最後のコマで止まる。
		int frame = defeatTimer_ / kDefeatFrameSpeed;
		if (frame >= defeatCount_[side]) frame = defeatCount_[side] - 1;
		tex = PickLoaded((side == 1) ? texDefeatRight_ : texDefeatLeft_, kDefeatFrames, frame);
		if (tex >= 0 && defeatSheet_[side]) srcX = frame * kSpriteSize;
	}
	else if (throwTimer_ >= 0) {
		int frame = throwTimer_ / kThrowFrameSpeed;
		if (frame >= kAnimFrames) frame = kAnimFrames - 1;
		tex = PickLoaded(texThrow_, kAnimFrames, frame);
		flip = ((facing_ == 1) != kThrowArtFacesRight);   // there is only one set of throw pictures / 投げの絵は1種類しかない
	}
	else if (!onGround_) {
		// In the air: a run frame / 空中: 走りの1コマ
		tex = PickLoaded(runTex, kAnimFrames, kAirFrame);
	}
	else if (moving_) {
		// Running / 走り
		int frame = (runTimer_ / kRunFrameSpeed) % kAnimFrames;
		tex = PickLoaded(runTex, kAnimFrames, frame);
	}
	else {
		// Standing still: the idle animation / 立ち止まり: 立ちアニメ
		tex = PickLoaded(idleTex, kIdleFrames, idleFrame);
		if (tex >= 0 && idleSheet_[side]) srcX = idleFrame * kSpriteSize;
	}

	// The picture we wanted is missing: show the idle picture, then any run picture, instead of a box.
	// 使いたい絵がない場合: 箱の代わりに、立ちの絵、次に走りの絵のどれかを表示する。
	if (tex < 0) {
		flip = false;
		srcX = 0;
		tex = PickLoaded(idleTex, kIdleFrames, idleFrame);
		if (tex >= 0 && idleSheet_[side]) srcX = idleFrame * kSpriteSize;
		if (tex < 0) tex = PickLoaded(runTex, kAnimFrames, 0);
	}

	if (tex < 0) {
		// No picture at all yet: a green box / まだ絵が1枚もない: 緑の箱
		Novice::DrawBox((int)(x_ - w_ * 0.5f), (int)(y_ - h_ * 0.5f), (int)w_, (int)h_,
			0.0f, kColorPlayer, kFillModeSolid);
		return;
	}

	// The picture is placed so that the feet touch the floor.
	// 足が床につくように絵を配置する。
	int left = (int)(x_ - (float)kSpriteSize * 0.5f);
	int right = left + kSpriteSize;
	int top = (int)(y_ + h_ * 0.5f) - kSpriteFootRow;
	int bottom = top + kSpriteSize;

	if (flip) {
		Novice::DrawQuad(right, top, left, top, right, bottom, left, bottom,
			srcX, 0, kSpriteSize, kSpriteSize, tex, 0xFFFFFFFF);
	}
	else {
		Novice::DrawQuad(left, top, right, top, left, bottom, right, bottom,
			srcX, 0, kSpriteSize, kSpriteSize, tex, 0xFFFFFFFF);
	}
}

// Draw the thrown mugs / cans. Only the visible part of each image is drawn, so they spin around their own center.
// 投げたカップと缶を描画する。各画像の絵がある部分だけを描くので、自分の中心で回転する。
void Player::DrawShots() {
	for (const auto& shot : shots_) {
		int srcX = shotSrc_[shot.type][0];
		int srcY = shotSrc_[shot.type][1];
		int srcW = shotSrc_[shot.type][2];
		int srcH = shotSrc_[shot.type][3];

		float longest = (float)(srcW > srcH ? srcW : srcH);
		float scale = kShotDrawSize[shot.type] / longest;

		DrawSpriteRotated(texShot_[shot.type], srcX, srcY, srcW, srcH,
			shot.x, shot.y, (float)srcW * scale, (float)srcH * scale, shot.angle,
			shot.w, shot.h, kColorShot);
	}
}

// A list of the images that were not found, shown in the top-left corner of the screen.
// 見つからなかった画像の一覧を、画面の左上に表示する。
void Player::DrawMissingFileWarning() {
	if (!kShowMissingFileWarning || g_missingFiles.empty()) return;

	Novice::ScreenPrintf(20, 20, "IMAGES NOT FOUND (%d): check these paths", (int)g_missingFiles.size());
	for (size_t i = 0; i < g_missingFiles.size() && i < 4; i++) {
		Novice::ScreenPrintf(20, 44 + (int)i * 20, "%s", g_missingFiles[i].c_str());
	}
}

// Draw the charges at the bottom of the screen, like bullets in a gun.
// A full slot shows the picture of what will be thrown. The slot that is recharging fills up from the bottom.
// 画面の下に、銃の弾のようにチャージを表示する。
// チャージがあるスロットは、投げるものの絵を表示する。回復中のスロットは下から満たされていく。
void Player::DrawCharges() {
	bool flashRed = noChargeFlash_ > 0 && (noChargeFlash_ / 4) % 2 == 0;
	unsigned int borderColor = flashRed ? kColorChargeEmpty : kColorChargeFrame;

	for (int i = 0; i < kMaxCharges; i++) {
		int x = kChargeX + i * (kChargeSlot + kChargeGap);
		int y = kChargeY;

		Novice::DrawBox(x - kChargeBorder, y - kChargeBorder,
			kChargeSlot + kChargeBorder * 2, kChargeSlot + kChargeBorder * 2, 0.0f, borderColor, kFillModeSolid);
		Novice::DrawBox(x, y, kChargeSlot, kChargeSlot, 0.0f, kColorChargeBack, kFillModeSolid);

		if (i < charges_) {
			// The picture of the thing this charge throws, fitted into the slot. / このチャージが投げるものの絵を、スロットに合わせて描く。
			int type = chargeType_[i];
			int srcW = shotSrc_[type][2];
			int srcH = shotSrc_[type][3];
			float longest = (float)(srcW > srcH ? srcW : srcH);
			float scale = kChargeIconSize / longest;
			DrawSpriteRotated(texShot_[type], shotSrc_[type][0], shotSrc_[type][1], srcW, srcH,
				(float)x + (float)kChargeSlot * 0.5f, (float)y + (float)kChargeSlot * 0.5f,
				(float)srcW * scale, (float)srcH * scale, 0.0f,
				kChargeIconSize, kChargeIconSize, kColorShot);
		}
		else if (i == charges_) {
			// This slot is recharging: it fills up from the bottom. / このスロットは回復中: 下から満たされていく。
			int fillH = kChargeSlot * rechargeTimer_ / kRechargeFrames;
			Novice::DrawBox(x, y + kChargeSlot - fillH, kChargeSlot, fillH, 0.0f, kColorChargeFill, kFillModeSolid);
		}
	}
}
// Shadow gets smaller the higher you jump, so it is easy to judge the landing.
// 高くジャンプするほど影が小さくなり、着地位置が分かりやすい。
void Player::DrawShadow() {
	float height = groundY_ - (y_ + h_ * 0.5f);   // 0 on the ground / 地面なら0
	float scale = 1.0f - height / kShadowFadeHeight;
	if (scale < kShadowMinScale) scale = kShadowMinScale;

	Novice::DrawEllipse((int)x_, (int)groundY_,
		(int)(kShadowW * scale), (int)(kShadowH * scale),
		0.0f, kColorShadow, kFillModeSolid);
}

// Green HP bar in the bottom left corner. / 左下の緑のHPバー
void Player::DrawHpBar() {
	int fillW = kHpBarW * hp_ / maxHp_;

	// white frame, dark background, then the green bar / 白い枠、暗い背景、緑のゲージの順に描画
	Novice::DrawBox(kHpBarX - kHpBarBorder, kHpBarY - kHpBarBorder,
		kHpBarW + kHpBarBorder * 2, kHpBarH + kHpBarBorder * 2, 0.0f, kColorHpFrame, kFillModeSolid);
	Novice::DrawBox(kHpBarX, kHpBarY, kHpBarW, kHpBarH, 0.0f, kColorHpBack, kFillModeSolid);
	Novice::DrawBox(kHpBarX, kHpBarY, fillW, kHpBarH, 0.0f, kColorHpGreen, kFillModeSolid);
}