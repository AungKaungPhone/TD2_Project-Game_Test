#pragma once
#include <string>
#include <vector>

// ============================================================
//  Sound: menu music, game music, throw sounds and hit sounds
//  サウンド: メニューBGM、ゲームBGM、投げる音、ヒット音
//  Throw1-3 and Hit1-5 are picked at random (never the same one twice in a row).
//  Throw1〜3 と Hit1〜5 はランダムに選ばれる（同じ音が2回続くことはない）。
// ============================================================
class Sound {
public:
	Sound();

	void LoadResources();      // call ONCE at startup / 起動時に1回だけ呼ぶ

	void PlayMenuBgm();        // main menu music (does nothing if already playing) / メニューBGM（すでに鳴っていれば何もしない）
	void PlayGameBgm();        // fight music / 戦闘BGM
	void StopBgm();            // stop the music / BGMを止める

	void PlayVictory();        // the boss was defeated (plays once) / ボスを倒した（1回だけ再生）
	void PlayDefeat();         // the player was defeated (plays once) / プレイヤーが倒された（1回だけ再生）
	void PlaySecondPhase();    // phase 2 music: stops the game music and loops SecondPhase / フェーズ2の音楽: ゲームBGMを止めて SecondPhase をループ再生

	void PlayThrow();          // a random throw sound / ランダムな投げる音
	void PlayHit();            // a random hit sound / ランダムなヒット音
	void PlayLaser();          // the boss laser sound / ボスのレーザー音
	void PlayPaper();          // the boss paper sound / ボスの紙音

	// Shows the names of the sounds that were not found (top right). Call at the end of drawing.
	// 見つからなかった音の名前を表示する（右上）。描画の最後に呼ぶ。
	void DrawMissingWarning();

private:
	static const int kThrowCount = 3;
	static const int kHitCount = 5;

	int LoadSound(const char* name);   // find the file by name and load it, or -1 / 名前でファイルを探して読み込む。なければ -1
	void PlayBgm(int handle);
	int PickRandom(int count, int* last);

	int bgmMenu_;
	int bgmGame_;
	int seVictory_;
	int seDefeat_;
	int seSecondPhase_;
	int throwSe_[kThrowCount];
	int hitSe_[kHitCount];
	int seLaser_;
	int sePaper_;

	int bgmVoice_;       // the music that is playing now (voice handle) / 今鳴っているBGM（再生ハンドル）
	int currentBgm_;     // which music it is (sound handle) / どのBGMか（音のハンドル）
	int lastThrow_;
	int lastHit_;

	std::vector<std::string> missing_;
};