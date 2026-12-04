#include <Novice.h>
#include "Boss.h"
#include "Player.h"
#include "Collision.h"
#include "Screens.h"
#include "Sound.h"

const char kWindowTitle[] = "5241_GC1C_キムラ_GC1D_アウンカウン_GC1D_ショウ_落ちつけ_ボス";

// Game flow / ゲームの流れ
enum class GameState {
	Title,      // main menu / メインメニュー
	Playing,    // fighting the boss / ボス戦
	Paused,     // paused / 一時停止
	GameOver,   // the player was defeated / プレイヤーが倒された
	Victory     // the boss was defeated / ボスを倒した
};

// Entry point of the Windows app (main function)
// Windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {

	// Initialize the library / ライブラリの初期化
	Novice::Initialize(kWindowTitle, 1920, 1200);

	// Boxes that receive key input / キー入力結果を受け取る箱
	char keys[256] = { 0 };
	char preKeys[256] = { 0 };

	// ---- Created ONCE, before the loop / ループの前に1回だけ作る ----
	Boss boss;
	boss.LoadResources();

	Player player;
	player.LoadResources();

	Screens screens;
	screens.LoadResources();

	Sound sound;
	sound.LoadResources();
	sound.PlayMenuBgm();   // music of the main menu / メインメニューの音楽

	// Background image, the same size as the window.
	// ウィンドウと同じ大きさの背景画像
	int bgTexture = Novice::LoadTexture("./Resources/Boss/Office.png");

	// ---- Game flow data / ゲームの流れのデータ ----
	GameState state = GameState::Title;
	int playFrames = 0;    // frames spent fighting / 戦っているフレーム数
	int endTimer = 0;      // short wait before the end screen appears / 結果画面が出るまでの短い待ち時間
	int lastPhase = 1;     // the boss phase of the last frame (to play a sound when phase 2 starts) / 前のフレームのボスのフェーズ（フェーズ2の開始音用）
	bool quit = false;

	// True only on the frame the key is pressed / キーを押したフレームだけtrue
	auto pressed = [&](int key) { return preKeys[key] == 0 && keys[key] != 0; };

	// Start a new fight / 新しく戦いを始める
	auto startGame = [&]() {
		boss.Reset();
		player.Reset();
		playFrames = 0;
		endTimer = 0;
		lastPhase = 1;
		state = GameState::Playing;
		screens.StartFade();
		sound.PlayGameBgm();
		};

	// Back to the main menu / メインメニューに戻る
	auto goToTitle = [&]() {
		boss.Reset();
		player.Reset();
		playFrames = 0;
		endTimer = 0;
		state = GameState::Title;
		screens.StartTitle();
		screens.StartFade();
		sound.PlayMenuBgm();
		};

	// Loop until the window's X button is pressed / ウィンドウの×ボタンが押されるまでループ
	while (Novice::ProcessMessage() == 0 && !quit) {
		// Start of the frame / フレームの開始
		Novice::BeginFrame();

		// Get key input / キー入力を受け取る
		memcpy(preKeys, keys, 256);
		Novice::GetHitKeyStateAll(keys);

		///
		/// ↓更新処理ここから (update starts here)
		///
		screens.Update();

		switch (state) {
		case GameState::Title:
			// ENTER starts the game, ESC quits / ENTERでゲーム開始、ESCで終了
			if (pressed(DIK_RETURN) || pressed(DIK_NUMPADENTER)) startGame();
			else if (pressed(DIK_ESCAPE)) quit = true;
			break;

		case GameState::Playing:
			// Tell the player where the boss is (the coffee is thrown at him).
			// プレイヤーにボスの位置を教える（コーヒーはボスに向かって飛ぶ）。
			player.SetAimTarget(boss.GetPos().x, boss.GetPos().y);
			player.Update(keys, preKeys);
			if (player.ConsumeThrowEvent()) sound.PlayThrow();   // random throw sound / ランダムな投げる音

			// Tell the boss where the player is / ボスにプレイヤーの位置を教える
			boss.SetTarget({ player.GetX(), player.GetY() });
			boss.Update();
			if (boss.ConsumePaperEvent()) sound.PlayPaper();   // paper starts to fall / 紙が降り始める
			if (boss.ConsumeLaserEvent()) sound.PlayLaser();   // laser beam fires / レーザー発射

			// The boss enters phase 2: play the SecondPhase sound once.
			// ボスがフェーズ2に入った: SecondPhase の音を1回鳴らす。
			if (lastPhase == 1 && boss.GetPhase() == 2) sound.PlaySecondPhase();
			lastPhase = boss.GetPhase();

			// Check every boss attack against the player.
			// ボスの全ての攻撃とプレイヤーの当たり判定を調べる。
			// A hit on the player plays a random hit sound. / プレイヤーに当たったら、ランダムなヒット音を鳴らす。
			if (CheckBossAttackHits(boss, player) > 0) sound.PlayHit();

			// Check the coffee mugs the player threw (N key) against the boss.
			// プレイヤーが投げた（Nキー）コーヒーカップとボスの当たり判定を調べる。
			// A hit on the boss plays a random hit sound too. / ボスに当たったときも、ランダムなヒット音を鳴らす。
			if (CheckPlayerShotsHitBoss(player, boss) > 0) sound.PlayHit();

			playFrames++;

			// Pause with ESC or P / ESCまたはPでポーズ
			if (pressed(DIK_ESCAPE) || pressed(DIK_P)) {
				state = GameState::Paused;
			}

			// Show the end screen a moment after the fight is decided.
			// 勝負がついてから少し待って、結果画面を出す。
			if (player.IsDead()) {
				if (endTimer == 0) {   // the moment the player is defeated / プレイヤーが倒された瞬間
					sound.StopBgm();
					sound.PlayDefeat();
				}
				endTimer++;
				if (endTimer >= 90) {
					state = GameState::GameOver;
					sound.StopBgm();
					screens.StartFade();
				}
			}
			else if (boss.IsDead()) {
				endTimer++;
				if (endTimer >= 150) {   // enough time to watch him fall / 倒れるところを見せる時間
					state = GameState::Victory;
					sound.StopBgm();
					sound.PlayVictory();
					screens.StartVictory();
				}
			}
			break;

		case GameState::Paused:
			if (pressed(DIK_ESCAPE) || pressed(DIK_P)) state = GameState::Playing;
			else if (pressed(DIK_M)) goToTitle();
			break;

		case GameState::GameOver:
			// The boss keeps moving behind the screen / ボスは画面の後ろで動き続ける
			boss.SetTarget({ player.GetX(), player.GetY() });
			boss.Update();
			player.SetAimTarget(boss.GetPos().x, boss.GetPos().y);
			player.Update(keys, preKeys);

			if (pressed(DIK_RETURN) || pressed(DIK_NUMPADENTER)) startGame();
			else if (pressed(DIK_M) || pressed(DIK_ESCAPE)) goToTitle();
			break;

		case GameState::Victory:
			boss.Update();   // he stands there and plays the idle animation / その場で待機アニメーションを再生

			if (pressed(DIK_RETURN) || pressed(DIK_NUMPADENTER)) startGame();
			else if (pressed(DIK_M) || pressed(DIK_ESCAPE)) goToTitle();
			break;
		}
		///
		/// ↑更新処理ここまで (update ends here)
		///

		///
		/// ↓描画処理ここから (draw starts here)
		///
		// Draw the background first, so everything else is drawn on top of it.
		// 背景を最初に描画し、ほかのものをその上に重ねる
		Novice::DrawSprite(0, 0, bgTexture, 1.0f, 1.0f, 0.0f, 0xFFFFFFFF);

		switch (state) {
		case GameState::Title:
			screens.DrawTitle();
			break;

		case GameState::Playing:
			boss.Draw();
			player.Draw();
			screens.DrawHud(player);
			screens.DrawTutorial(keys, playFrames);   // the controls, shown at the start of the fight / 戦い始めに操作説明を表示
			break;

		case GameState::Paused:
			boss.Draw();
			player.Draw();
			screens.DrawHud(player);
			screens.DrawPaused();
			break;

		case GameState::GameOver:
			boss.Draw();
			player.Draw();
			screens.DrawGameOver();
			break;

		case GameState::Victory:
			boss.Draw();
			player.Draw();
			screens.DrawVictory(playFrames, player.GetHp(), player.GetMaxHp());
			break;
		}

		// The fade is drawn last, over everything / フェードは最後に、すべての上に描画
		screens.DrawFade();
		sound.DrawMissingWarning();   // only shown if a sound file is missing / 音のファイルがない時だけ表示
		///
		/// ↑描画処理ここまで (draw ends here)
		///

		// End of the frame / フレームの終了
		Novice::EndFrame();
	}

	// Finalize the library / ライブラリの終了
	Novice::Finalize();
	return 0;
}