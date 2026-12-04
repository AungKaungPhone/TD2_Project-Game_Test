#include "Sound.h"
#include <Novice.h>
#include <stdio.h>
#include <stdlib.h>
#include <fstream>

// ============================================================
//  Settings: change them here / 設定: 変更したいときはここを変える
// ============================================================
namespace {

	// Folders to look in, in this order. Add your folder here if the sounds are somewhere else.
	// この順番でフォルダを探す。音が別の場所にある場合は、ここにフォルダを追加する。
	const char* const kFolders[] = {
		"./Resources/Boss/Audios/",   // your folder / あなたのフォルダ
		"./Resources/Audios/",
		"./Resources/Sound/",
		"./Resources/Sounds/",
		"./Resources/Audio/",
		"./Resources/Boss/Sound/",
		"./Resources/Boss/Sounds/",
		"./Resources/Boss/Audio/",
		"./Resources/Boss/",
		"./Resources/",
	};
	const int kFolderCount = (int)(sizeof(kFolders) / sizeof(kFolders[0]));

	// File endings to try. Your files are "Game.mp3" and "Hit1.mp3.m4a" (the ending after the name).
	// 試すファイルの末尾。あなたのファイルは "Game.mp3" や "Hit1.mp3.m4a"（名前の後ろの部分）。
	const char* const kEndings[] = { ".wav", ".mp3.wav", ".mp3", ".ogg", ".mp3.m4a", ".m4a" };
	const int kEndingCount = (int)(sizeof(kEndings) / sizeof(kEndings[0]));

	// Volumes: 0.0 = silent, 1.0 = full / 音量: 0.0 = 無音、1.0 = 最大
	const float kBgmVolume = 0.35f;
	const float kThrowVolume = 0.6f;
	const float kHitVolume = 0.35f;
	const float kPaperVolume = 0.35f;
	const float kLaserVolume = 0.35f;
	const float kJingleVolume = 0.7f;   // Victory, Defeat and SecondPhase / Victory・Defeat・SecondPhase

	// Does the file exist? Loading a missing file can crash, so we check first.
	// ファイルがあるか調べる。存在しないファイルを読み込むと落ちることがあるので、先に確認する。
	bool FileExists(const char* path) {
		std::ifstream file(path, std::ios::binary);
		return file.good();
	}

} // namespace

Sound::Sound() {
	bgmMenu_ = -1;
	bgmGame_ = -1;
	seVictory_ = -1;
	seDefeat_ = -1;
	seSecondPhase_ = -1;
	for (int i = 0; i < kThrowCount; i++) throwSe_[i] = -1;
	for (int i = 0; i < kHitCount; i++) hitSe_[i] = -1;
	bgmVoice_ = -1;
	currentBgm_ = -1;
	lastThrow_ = -1;
	lastHit_ = -1;
	seLaser_ = -1;
	sePaper_ = -1;
}

// ------------------------------------------------------------------
// Look for "name" + ending in every folder, and load the first file found.
// すべてのフォルダで「名前 + 末尾」のファイルを探し、最初に見つかったものを読み込む。
// ------------------------------------------------------------------
int Sound::LoadSound(const char* name) {
	char path[256];

	for (int f = 0; f < kFolderCount; f++) {
		for (int e = 0; e < kEndingCount; e++) {
			snprintf(path, sizeof(path), "%s%s%s", kFolders[f], name, kEndings[e]);
			if (FileExists(path)) return Novice::LoadAudio(path);
		}
	}

	missing_.push_back(name);
	return -1;
}

void Sound::LoadResources() {
	missing_.clear();

	bgmMenu_ = LoadSound("MainMenu");
	bgmGame_ = LoadSound("Game");
	seVictory_ = LoadSound("Victory");
	seDefeat_ = LoadSound("Defeat");
	seSecondPhase_ = LoadSound("SecondPhase");
	seLaser_ = LoadSound("Laser");
	sePaper_ = LoadSound("Paper");

	char name[32];
	for (int i = 0; i < kThrowCount; i++) {
		snprintf(name, sizeof(name), "Throw%d", i + 1);
		throwSe_[i] = LoadSound(name);
	}
	for (int i = 0; i < kHitCount; i++) {
		snprintf(name, sizeof(name), "Hit%d", i + 1);
		hitSe_[i] = LoadSound(name);
	}
}

// ============================================================
//  Music / BGM
// ============================================================
void Sound::PlayBgm(int handle) {
	if (handle < 0) return;
	if (currentBgm_ == handle && bgmVoice_ >= 0) return;   // already playing / すでに再生中

	StopBgm();
	bgmVoice_ = Novice::PlayAudio(handle, true, kBgmVolume);   // true = loop / true = ループ
	currentBgm_ = handle;
}

void Sound::PlayMenuBgm() { PlayBgm(bgmMenu_); }
void Sound::PlayGameBgm() { PlayBgm(bgmGame_); }

void Sound::StopBgm() {
	if (bgmVoice_ >= 0) Novice::StopAudio(bgmVoice_);
	bgmVoice_ = -1;
	currentBgm_ = -1;
}

// ============================================================
//  Sound effects: picked at random, never the same one twice in a row
//  効果音: ランダムに選ぶ。同じ音が2回続くことはない
// ============================================================
int Sound::PickRandom(int count, int* last) {
	int pick = rand() % count;
	if (count > 1) {
		while (pick == *last) pick = rand() % count;
	}
	*last = pick;
	return pick;
}

void Sound::PlayVictory() {
	if (seVictory_ >= 0) Novice::PlayAudio(seVictory_, false, kJingleVolume);
}

void Sound::PlayDefeat() {
	if (seDefeat_ >= 0) Novice::PlayAudio(seDefeat_, false, kJingleVolume);
}

void Sound::PlaySecondPhase() {
	PlayBgm(seSecondPhase_);   // the phase 2 music: the game music stops and this one loops / フェーズ2の音楽: ゲームBGMは止まり、これがループ再生される
}

void Sound::PlayThrow() {
	int handle = throwSe_[PickRandom(kThrowCount, &lastThrow_)];
	if (handle >= 0) Novice::PlayAudio(handle, false, kThrowVolume);
}

void Sound::PlayHit() {
	int handle = hitSe_[PickRandom(kHitCount, &lastHit_)];
	if (handle >= 0) Novice::PlayAudio(handle, false, kHitVolume);
}

void Sound::PlayLaser() {
	if (seLaser_ >= 0) Novice::PlayAudio(seLaser_, false, kLaserVolume);
}

void Sound::PlayPaper() {
	if (sePaper_ >= 0) Novice::PlayAudio(sePaper_, false, kPaperVolume);
}

// ============================================================
//  Warning: which sounds were not found / 警告: 見つからなかった音
// ============================================================
void Sound::DrawMissingWarning() {
	if (missing_.empty()) return;

	Novice::ScreenPrintf(1300, 20, "SOUNDS NOT FOUND (%d):", (int)missing_.size());
	for (size_t i = 0; i < missing_.size() && i < 4; i++) {
		Novice::ScreenPrintf(1300, 44 + (int)i * 20, "%s", missing_[i].c_str());
	}
	Novice::ScreenPrintf(1300, 44 + 4 * 20, "Put them in Resources/Boss/Audios/");
}