#pragma once

class Player;

// ============================================================
//  Screens: title menu, HUD, pause, game over, victory and fade
//  All screens are your own 1920x1200 images. If an image is missing, a simple placeholder is shown.
//  画面表示: タイトルメニュー、HUD、ポーズ、ゲームオーバー、勝利、フェード
//  すべての画面は、あなたが作った1920x1200の画像を使う。画像がない場合は、簡単な仮の表示になる。
// ============================================================
class Screens {
public:
	void LoadResources();     // call ONCE at startup / 起動時に1回だけ呼ぶ
	void Update();            // every frame (animations, fade) / 毎フレーム（アニメーションとフェード）

	void StartFade();         // fade in from black / 黒からフェードイン
	void StartTitle();        // restart the title animation / タイトルのアニメーションを最初から
	void StartVictory();      // start the confetti / 紙吹雪を開始

	// Each Draw function draws ONE screen. Call it after the game is drawn.
	// 各Draw関数は1つの画面を描画する。ゲーム本体を描いた後に呼ぶ。
	void DrawTitle();
	void DrawHud(const Player& player);
	void DrawTutorial(const char* keys, int playFrames);   // the controls (shown at the start of the fight) / 操作説明（戦い始めに表示）
	void DrawPaused();
	void DrawGameOver();
	void DrawVictory(int playFrames, int hpLeft, int hpMax);
	void DrawFade();          // call LAST / 一番最後に呼ぶ

private:
	// Confetti for the victory screen / 勝利画面の紙吹雪
	struct Particle {
		float x, y;
		float vy;
		float sway, phase;
		int w, h;
		unsigned int color;
	};
	static const int kParticleCount = 60;

	// The cursor animation can have up to this many frames / カーソルアニメーションの最大コマ数
	static const int kMaxStartFrames = 32;

	void LoadStartFrames();
	void SpawnParticle(int index);
	void UpdateParticles();
	void DrawParticles();
	int DrawNumber(int value, int minDigits, int x, int y);   // draw a number with the number pictures, returns the X where it ends / 数字の絵で数を描画し、終わりのX座標を返す

	Particle particles_[kParticleCount] = {};
	int frame_ = 0;           // always counting / 常にカウント
	int titleFrame_ = 0;      // frames since the title appeared / タイトルが出てからのフレーム数
	int fadeAlpha_ = 0;       // 255 = black, 0 = clear / 255 = 真っ黒、0 = 透明

	// ---- Resources (-1 = not loaded: a placeholder is drawn instead) ----
	// ---- リソース（-1 = 未読み込み。代わりに仮の表示を描画）----
	int texTitle_ = -1;                     // main menu, 1920x1200 / メインメニュー
	int texStart_[kMaxStartFrames] = {};         // cursor animation frames, 1920x1200 each / カーソルアニメーションの各コマ
	int startFrameCount_ = 0;               // how many cursor frames were found / 見つかったカーソルのコマ数
	int texGameOver_ = -1;
	int texVictory_ = -1;
	int texPaused_ = -1;
	int enterSrc_[4] = {};                  // the visible part of the ENTER picture: x, y, width, height / ENTERの絵の見えている部分: x, y, 幅, 高さ
	int texEnter_ = -1;                     // the ENTER picture of the main menu (169 x 140) / メインメニューのENTERの絵（169 x 140）
	int texNumber_[10] = {};                // pictures of the digits 0 to 9 (56 x 88) / 数字0〜9の絵（56 x 88）
};