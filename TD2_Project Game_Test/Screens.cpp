#include "Screens.h"
#include "Player.h"
#include "PngBounds.h"
#include <Novice.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <fstream>

// ============================================================
//  Image files and layout: change them here
//  画像ファイルと配置: 変更したいときはここを変える
// ============================================================
namespace {

	// ---- Full-screen images (1920x1200) / 画面いっぱいの画像 ----
	// A missing file is simply skipped: a placeholder is shown instead.
	// ファイルがなくてもエラーにならない。代わりに仮の表示が出る。
	const char* const kPathTitle = "./Resources/Boss/title.png";
	const char* const kPathPaused = "./Resources/Boss/paused.png";

	// ---- Win screen (clear.png), game over screen (gameover.png) and the number pictures (0.png to 9.png) ----
	// Each file is looked for in these folders, in this order. Add your folder here if they are somewhere else.
	// ---- クリア画面（clear.png）、ゲームオーバー画面（gameover.png）、数字の絵（0.png 〜 9.png）----
	// 各ファイルは、この順番でフォルダを探す。別の場所にある場合は、ここにフォルダを追加する。
	const char* const kScreenFolders[] = {
		"./Resources/clear/",
		"./Resources/Boss/clear/",
		"./Resources/Boss/",
		"./Resources/Boss/Screens/",
		"./Resources/Boss/Screen/",
		"./Resources/Boss/UI/",
		"./Resources/Boss/Numbers/",
		"./Resources/Boss/Number/",
		"./Resources/Boss/numbers/",
		"./Resources/Boss/number/",
		"./Resources/",
		"./Resources/Numbers/",
		"./Resources/UI/",
	};
	const int kScreenFolderCount = (int)(sizeof(kScreenFolders) / sizeof(kScreenFolders[0]));

	// ---- Where the numbers go on the win screen (top-left of the first digit) ----
	// ---- クリア画面で数字を置く位置（最初の数字の左上）----
	const int kWinTimeX = 850;
	const int kWinTimeY = 478;
	const int kWinHpX = 850;
	const int kWinHpY = 646;

	// ---- The number pictures / 数字の絵 ----
	const int kDigitW = 56;
	const int kDigitH = 88;
	const int kDigitGap = 4;       // space between two digits / 数字と数字の間隔
	const int kColonW = 32;        // width of the ":" between minutes and seconds / 分と秒の間の「:」の幅

	// ---- Cursor animation on the title / タイトルのカーソルアニメーション ----
	// The code looks for these file names in order (frame numbers 1, 2, 3 ... or 0, 1, 2 ...).
	// If your files are named differently, add the pattern to this list.
	// この順番でファイル名を探す（番号は 1, 2, 3 ... または 0, 1, 2 ...）。
	// ファイル名が違う場合は、このリストにパターンを追加する。
	const char* const kStartPatterns[] = {
		"./Resources/Boss/start/start%d.png",
		"./Resources/Boss/start/start%02d.png",
		"./Resources/Boss/start/start_%d.png",
		"./Resources/Boss/start/start-%d.png",
		"./Resources/Boss/start/start (%d).png",
	};
	const int kStartPatternCount = (int)(sizeof(kStartPatterns) / sizeof(kStartPatterns[0]));
	const char* const kStartSingle = "./Resources/Boss/start/start.png";   // used if there is only one picture / 画像が1枚だけの場合

	const int kStartFrameSpeed = 6;   // game frames per cursor frame (bigger = slower) / カーソル1コマのフレーム数（大きいほど遅い）

	// ---- Screen / 画面 ----
	const int kScreenW = 1920;
	const int kScreenH = 1200;
	const int kCenterX = kScreenW / 2;

	// ---- Colors (RRGGBBAA) / 色 ----
	const unsigned int kColorWhite = 0xFFFFFFFF;

	// Cover the whole screen with one color / 画面全体を1色で覆う
	void FillScreen(unsigned int color) {
		Novice::DrawBox(0, 0, kScreenW, kScreenH, 0.0f, color, kFillModeSolid);
	}

	// Draw a 1920x1200 image at the top-left corner of the window.
	// 1920x1200の画像をウィンドウの左上に合わせて描画する。
	// If the picture is not exactly 1920x1200, it is stretched to fit, so it always covers the whole window.
	// 画像が1920x1200ちょうどでなくても、画面いっぱいに引き伸ばして表示する。
	struct FullScreenScale {
		int tex;
		float scaleX;
		float scaleY;
	};
	FullScreenScale gFullScale[8] = {};
	int gFullScaleCount = 0;

	void DrawFullScreen(int tex) {
		float scaleX = 1.0f;
		float scaleY = 1.0f;
		for (int i = 0; i < gFullScaleCount; i++) {
			if (gFullScale[i].tex == tex) {
				scaleX = gFullScale[i].scaleX;
				scaleY = gFullScale[i].scaleY;
			}
		}
		Novice::DrawSprite(0, 0, tex, scaleX, scaleY, 0.0f, kColorWhite);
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

	// Look for a file in every folder of the list and load the first one found, or -1.
	// リストのすべてのフォルダでファイルを探し、最初に見つかったものを読み込む。なければ -1。
	char gLastLoadedPath[256] = "";   // the file loaded last by LoadFromScreenFolders / 最後に読み込んだファイル

	int LoadFromScreenFolders(const char* fileName, bool fullScreen = false) {
		char path[256];
		for (int i = 0; i < kScreenFolderCount; i++) {
			snprintf(path, sizeof(path), "%s%s", kScreenFolders[i], fileName);
			if (FileExists(path)) {
				int tex = Novice::LoadTexture(path);
				snprintf(gLastLoadedPath, sizeof(gLastLoadedPath), "%s", path);
				PngBounds bounds = {};
				if (fullScreen && gFullScaleCount < 8 && GetPngOpaqueBounds(path, &bounds) && bounds.imageW > 0 && bounds.imageH > 0) {
					gFullScale[gFullScaleCount].tex = tex;
					gFullScale[gFullScaleCount].scaleX = (float)kScreenW / (float)bounds.imageW;
					gFullScale[gFullScaleCount].scaleY = (float)kScreenH / (float)bounds.imageH;
					gFullScaleCount++;
				}
				return tex;
			}
		}
		return -1;
	}

	// The ":" between minutes and seconds, drawn with two small boxes (there is no picture for it).
	// 分と秒の間の「:」。専用の絵がないので、小さな四角形2つで描く。
	void DrawColon(int x, int y) {
		const unsigned int kColorDot = 0xFFE6B8FF;       // the same cream color as your numbers / 数字と同じクリーム色
		const unsigned int kColorDotEdge = 0x20140CFF;   // dark outline / 暗い縁取り
		const int kDotSize = 12;
		const int dotY[2] = { y + 24, y + 52 };
		for (int i = 0; i < 2; i++) {
			Novice::DrawBox(x + 8 - 2, dotY[i] - 2, kDotSize + 4, kDotSize + 4, 0.0f, kColorDotEdge, kFillModeSolid);
			Novice::DrawBox(x + 8, dotY[i], kDotSize, kDotSize, 0.0f, kColorDot, kFillModeSolid);
		}
	}

	// ---- Tutorial (the controls) / 操作説明 ----
	const int kTutorialFrames = 900;       // how long it is shown (60 = 1 second) / 表示する長さ（60 = 1秒）
	const int kTutorialX = 1380;           // top-left corner of the panel / パネルの左上
	const int kTutorialY = 990;
	const int kTutorialW = 500;
	const int kTutorialH = 190;
	const int kKeySize = 44;               // one key / キー1つの大きさ
	const int kKeyGap = 4;

	// One key: dark when up, bright when the player is pressing it.
	// キー1つ。押していない時は暗く、押している時は明るくなる。
	void DrawKeyCap(int x, int y, int w, bool down, const char* label) {
		const unsigned int kEdge = 0xFFFFFFFF;
		const unsigned int kUp = 0x3A3A52FF;
		const unsigned int kDown = 0x69F0AEFF;
		Novice::DrawBox(x - 2, y - 2, w + 4, kKeySize + 4, 0.0f, kEdge, kFillModeSolid);
		Novice::DrawBox(x, y, w, kKeySize, 0.0f, down ? kDown : kUp, kFillModeSolid);
		int textW = (int)strlen(label) * 8;
		Novice::ScreenPrintf(x + (w - textW) / 2, y + (kKeySize - 16) / 2, "%s", label);
	}

	// ---- The ENTER picture on the main menu (169 x 140) / メインメニューのENTERの絵 ----
	// Move it by changing these two numbers (top-left corner of the picture). / 位置はこの2つの数字で変える（絵の左上）。
	// The empty border of the picture is cut off, and the picture is centered under the START button.
	// 絵の透明な余白は切り取り、STARTボタンの下の中央に置く。
	const int kEnterCenterX = 960;          // center of the picture / 絵の中心X
	const int kEnterY = 985;                // top of the picture (the START button ends at about y 915) / 絵の上端（STARTボタンの下端は約y 915）
	const float kEnterScale = 1.0f;         // 1.0 = original size, 0.5 = half / 1.0 = 元の大きさ、0.5 = 半分
	const int kEnterPulseSpeed = 5;         // bigger = slower blinking / 大きいほど点滅がゆっくり

	// Confetti colors / 紙吹雪の色
	const unsigned int kConfettiColors[6] = {
		0xFF5252FF, 0xFFD54FFF, 0x69F0AEFF, 0x40C4FFFF, 0xE040FBFF, 0xFFFFFFFF
	};

} // namespace

// ============================================================
//  Setup / 初期設定
// ============================================================
void Screens::LoadResources() {
	texTitle_ = LoadIfExists(kPathTitle);
	texEnter_ = LoadFromScreenFolders("enter.png");   // Resources/clear/enter.png, Resources/Boss/clear/enter.png ...
	enterSrc_[0] = 0; enterSrc_[1] = 0; enterSrc_[2] = 169; enterSrc_[3] = 140;
	if (texEnter_ >= 0) {
		PngBounds enterBounds = {};
		if (GetPngOpaqueBounds(gLastLoadedPath, &enterBounds) && enterBounds.w > 0 && enterBounds.h > 0) {
			enterSrc_[0] = enterBounds.x;
			enterSrc_[1] = enterBounds.y;
			enterSrc_[2] = enterBounds.w;
			enterSrc_[3] = enterBounds.h;
		}
	}
	texGameOver_ = LoadFromScreenFolders("gameover.png", true);
	texVictory_ = LoadFromScreenFolders("clear.png", true);
	if (texVictory_ < 0) texVictory_ = LoadFromScreenFolders("victory.png", true);   // the old name / 以前の名前

	// The number pictures 0.png to 9.png / 数字の絵 0.png 〜 9.png
	for (int digit = 0; digit < 10; digit++) {
		char fileName[16];
		snprintf(fileName, sizeof(fileName), "%d.png", digit);
		texNumber_[digit] = LoadFromScreenFolders(fileName);
	}
	texPaused_ = LoadIfExists(kPathPaused);

	for (int i = 0; i < kMaxStartFrames; i++) texStart_[i] = -1;
	LoadStartFrames();

	StartTitle();
	StartFade();
}

// Find the cursor animation frames and load them.
// カーソルアニメーションの画像を探して読み込む。
void Screens::LoadStartFrames() {
	startFrameCount_ = 0;
	char path[256];

	// Try each file name pattern. The numbering may start at 1 or at 0.
	// ファイル名のパターンを順番に試す。番号は 1 から始まる場合も 0 から始まる場合もある。
	for (int p = 0; p < kStartPatternCount && startFrameCount_ == 0; p++) {
		for (int first = 1; first >= 0 && startFrameCount_ == 0; first--) {
			snprintf(path, sizeof(path), kStartPatterns[p], first);
			if (!FileExists(path)) continue;

			// Load the numbers one after another until one is missing.
			// 番号を順番に、ファイルがなくなるまで読み込む。
			for (int number = first; number < first + kMaxStartFrames; number++) {
				snprintf(path, sizeof(path), kStartPatterns[p], number);
				if (!FileExists(path)) break;
				texStart_[startFrameCount_] = Novice::LoadTexture(path);
				startFrameCount_++;
			}
		}
	}

	// Only one picture: use it as it is. / 画像が1枚だけの場合は、そのまま使う。
	if (startFrameCount_ == 0 && FileExists(kStartSingle)) {
		texStart_[0] = Novice::LoadTexture(kStartSingle);
		startFrameCount_ = 1;
	}
}

void Screens::StartFade() {
	fadeAlpha_ = 255;
}

void Screens::StartTitle() {
	titleFrame_ = 0;
}

void Screens::StartVictory() {
	for (int i = 0; i < kParticleCount; i++) {
		SpawnParticle(i);
		particles_[i].y = -(float)(rand() % kScreenH);   // start above the screen at different heights / 画面の上のバラバラな高さから開始
	}
	StartFade();
}

// ============================================================
//  Update / 更新
// ============================================================
void Screens::Update() {
	frame_++;
	titleFrame_++;
	if (fadeAlpha_ > 0) {
		fadeAlpha_ -= 10;
		if (fadeAlpha_ < 0) fadeAlpha_ = 0;
	}
	UpdateParticles();
}

// ============================================================
//  Confetti (victory) / 紙吹雪（勝利）
// ============================================================
void Screens::SpawnParticle(int index) {
	Particle& p = particles_[index];

	p.x = (float)(rand() % kScreenW);
	p.y = -30.0f;
	p.vy = 3.0f + (float)(rand() % 40) / 10.0f;
	p.sway = 0.5f + (float)(rand() % 10) / 10.0f;
	p.phase = (float)(rand() % 628) / 100.0f;
	p.w = 10 + rand() % 8;
	p.h = 14 + rand() % 10;
	p.color = kConfettiColors[rand() % 6];
}

void Screens::UpdateParticles() {
	for (int i = 0; i < kParticleCount; i++) {
		particles_[i].y += particles_[i].vy;
		if (particles_[i].y > (float)(kScreenH + 30)) {
			SpawnParticle(i);   // back to the top / 上に戻す
		}
	}
}

void Screens::DrawParticles() {
	for (int i = 0; i < kParticleCount; i++) {
		const Particle& p = particles_[i];
		float wave = sinf((float)frame_ * 0.04f + p.phase);
		Novice::DrawBox((int)(p.x + wave * 30.0f * p.sway), (int)p.y, p.w, p.h,
			wave * 0.5f, p.color, kFillModeSolid);
	}
}

// ============================================================
//  Title menu: your title image + the cursor animation on top
//  タイトルメニュー: あなたのタイトル画像 + その上にカーソルアニメーション
// ============================================================
void Screens::DrawTitle() {
	if (texTitle_ >= 0) {
		DrawFullScreen(texTitle_);
	}
	else {
		// Placeholder until title.png exists / title.png ができるまでの仮の表示
		FillScreen(0x202028FF);
		Novice::ScreenPrintf(kCenterX - 150, 560, "TITLE IMAGE NOT FOUND");
		Novice::ScreenPrintf(kCenterX - 150, 590, "Resources/Boss/title.png");
		Novice::ScreenPrintf(kCenterX - 90, 640, "PRESS ENTER");
	}

	// The cursor animation loops over the title. / カーソルアニメーションはタイトルの上でループする。
	if (startFrameCount_ > 0) {
		int frame = (titleFrame_ / kStartFrameSpeed) % startFrameCount_;
		DrawFullScreen(texStart_[frame]);
	}

	// The ENTER picture fades in and out gently so the player knows what to press.
	// ENTERの絵がゆっくり点滅して、押すキーを知らせる。
	if (texEnter_ >= 0) {
		float wave = 0.5f + 0.5f * sinf((float)titleFrame_ * 0.5f / (float)kEnterPulseSpeed);
		unsigned int alpha = (unsigned int)(150.0f + 105.0f * wave);   // 150 to 255 / 150〜255
		int drawW = (int)((float)enterSrc_[2] * kEnterScale);
		int drawH = (int)((float)enterSrc_[3] * kEnterScale);
		int left = kEnterCenterX - drawW / 2;
		Novice::DrawQuad(left, kEnterY, left + drawW, kEnterY, left, kEnterY + drawH, left + drawW, kEnterY + drawH,
			enterSrc_[0], enterSrc_[1], enterSrc_[2], enterSrc_[3], texEnter_, 0xFFFFFF00u | alpha);
	}
}

// ============================================================
//  HUD: the HP numbers next to the player's green bar
//  HUD: プレイヤーの緑のバーの横のHPの数字
//  (the bar is drawn by Player::Draw at x 40, y 1130)
//  （バーは Player::Draw が x 40, y 1130 に描画）
// ============================================================
void Screens::DrawHud(const Player& player) {
	Novice::ScreenPrintf(560, 1136, "%d / %d", player.GetHp(), player.GetMaxHp());
}

// ============================================================
//  Tutorial: WASD Move, SPACE Jump, Press N to Shoot
//  操作説明: WASD 移動、SPACE ジャンプ、N で投げる
//  Shown for the first seconds of a fight. Each key lights up while the player presses it.
//  戦い始めの数秒間だけ表示する。押しているキーは光る。
// ============================================================
void Screens::DrawTutorial(const char* keys, int playFrames) {
	if (playFrames >= kTutorialFrames) return;

	// dark panel behind the keys / キーの後ろの暗いパネル
	Novice::DrawBox(kTutorialX, kTutorialY, kTutorialW, kTutorialH, 0.0f, 0x000000A0, kFillModeSolid);

	const int step = kKeySize + kKeyGap;
	const int keyTop = kTutorialY + 20;

	// WASD (W on top, A S D below) / WASD（上にW、下にA S D）
	const int wasdX = kTutorialX + 24;
	DrawKeyCap(wasdX + step, keyTop, kKeySize, keys[DIK_W] != 0 || keys[DIK_UP] != 0, "W");
	DrawKeyCap(wasdX, keyTop + step, kKeySize, keys[DIK_A] != 0 || keys[DIK_LEFT] != 0, "A");
	DrawKeyCap(wasdX + step, keyTop + step, kKeySize, keys[DIK_S] != 0 || keys[DIK_DOWN] != 0, "S");
	DrawKeyCap(wasdX + step * 2, keyTop + step, kKeySize, keys[DIK_D] != 0 || keys[DIK_RIGHT] != 0, "D");
	Novice::ScreenPrintf(wasdX + 36, keyTop + step * 2 + 14, "MOVE");

	// SPACE / スペース
	const int spaceX = kTutorialX + 204;
	DrawKeyCap(spaceX, keyTop + step, 140, keys[DIK_SPACE] != 0, "SPACE");
	Novice::ScreenPrintf(spaceX + 54, keyTop + step * 2 + 14, "JUMP");

	// N / Nキー
	const int nX = kTutorialX + 392;
	DrawKeyCap(nX, keyTop + step, kKeySize, keys[DIK_N] != 0, "N");
	Novice::ScreenPrintf(nX - 36, keyTop + step * 2 + 14, "Press N to Shoot");
}

// ============================================================
//  Pause / ポーズ
// ============================================================
void Screens::DrawPaused() {
	FillScreen(0x000000A0);

	if (texPaused_ >= 0) {
		DrawFullScreen(texPaused_);
	}
	else {
		Novice::ScreenPrintf(kCenterX - 40, 540, "PAUSED");
		Novice::ScreenPrintf(kCenterX - 110, 580, "ESC / P : RESUME");
		Novice::ScreenPrintf(kCenterX - 110, 610, "M : MAIN MENU");
	}
}

// ============================================================
//  Game over (with the restart prompt) / ゲームオーバー（リスタートの案内つき）
// ============================================================
void Screens::DrawGameOver() {
	if (texGameOver_ >= 0) {
		DrawFullScreen(texGameOver_);
	}
	else {
		FillScreen(0x30000098);   // dark red / 暗い赤
		Novice::ScreenPrintf(kCenterX - 50, 540, "GAME OVER");
		Novice::ScreenPrintf(kCenterX - 110, 580, "ENTER : RESTART");
		Novice::ScreenPrintf(kCenterX - 110, 610, "M : MAIN MENU");
	}
}

// ============================================================
//  Victory / 勝利
// ============================================================
void Screens::DrawVictory(int playFrames, int hpLeft, int hpMax) {
	if (texVictory_ >= 0) {
		DrawFullScreen(texVictory_);

		// TIME : MM:SS  (the time of the fight) / 戦った時間
		int seconds = playFrames / 60;
		int x = DrawNumber(seconds / 60, 2, kWinTimeX, kWinTimeY);
		DrawColon(x, kWinTimeY);
		DrawNumber(seconds % 60, 2, x + kColonW, kWinTimeY);

		// HP LEFT : the HP the player has left / 残りのHP
		DrawNumber(hpLeft, 1, kWinHpX, kWinHpY);
	}
	else {
		FillScreen(0x00000088);

		int seconds = playFrames / 60;
		Novice::ScreenPrintf(kCenterX - 40, 520, "YOU WIN!");
		Novice::ScreenPrintf(kCenterX - 90, 560, "TIME    %02d:%02d", seconds / 60, seconds % 60);
		Novice::ScreenPrintf(kCenterX - 90, 590, "HP LEFT %d / %d", hpLeft, hpMax);
		Novice::ScreenPrintf(kCenterX - 110, 640, "ENTER : PLAY AGAIN");
		Novice::ScreenPrintf(kCenterX - 110, 670, "M : MAIN MENU");
	}

	DrawParticles();   // confetti on top / 紙吹雪を一番上に
}

// ============================================================
//  Draw a number with the pictures 0.png to 9.png (left aligned)
//  数字の絵（0.png 〜 9.png）で数を描画する（左揃え）
//  minDigits = 2 draws 5 as "05". Returns the X where the number ends.
//  minDigits = 2 なら 5 を「05」と描画する。数字が終わるX座標を返す。
// ============================================================
int Screens::DrawNumber(int value, int minDigits, int x, int y) {
	if (value < 0) value = 0;

	int digits[9];
	int count = 0;
	do {
		digits[count++] = value % 10;
		value /= 10;
	} while (value > 0 && count < 9);
	while (count < minDigits && count < 9) digits[count++] = 0;

	for (int i = count - 1; i >= 0; i--) {
		int tex = texNumber_[digits[i]];
		if (tex >= 0) {
			Novice::DrawSprite(x, y, tex, 1.0f, 1.0f, 0.0f, kColorWhite);
		}
		else {
			Novice::ScreenPrintf(x, y + kDigitH / 2, "%d", digits[i]);   // picture missing: plain text / 絵がない: 普通の文字
		}
		x += kDigitW + kDigitGap;
	}
	return x;
}

// ============================================================
//  Fade (draw this LAST) / フェード（一番最後に描画）
// ============================================================
void Screens::DrawFade() {
	if (fadeAlpha_ > 0) {
		unsigned int color = (unsigned int)fadeAlpha_;   // black with this alpha (RRGGBBAA) / このアルファ値の黒
		FillScreen(color);
	}
}