#pragma once
#include <vector>

// ============================================================
//  A coffee mug thrown by the player
//  プレイヤーが投げるコーヒーカップ
// ============================================================
struct Shot {
	float x, y;        // CENTER / 中心座標
	float vx, vy;      // velocity / 速度
	float w, h;        // hit box size / 当たり判定のサイズ
	float angle;       // rotation / 回転角
	float spin;        // rotation speed / 回転速度
	int type;          // 0 = coffeeCap1, 1 = coffeeCap2, 2 = Beer, 3 = Lipo, 4 = Ukon / 0 = コーヒー1、1 = コーヒー2、2 = ビール、3 = リポ、4 = ウコン
	int damage;        // damage to the boss / ボスに与えるダメージ
	bool alive;        // false = removed / falseなら削除される
};

// ============================================================
//  Player class: run, jump, throw coffee and HP
//  プレイヤークラス: 左右移動、ジャンプ、コーヒー投げ、HP
// ============================================================
class Player {
public:
	Player();

	void LoadResources();                                  // call ONCE at startup / 起動時に1回だけ呼ぶ
	void Update(const char* keys, const char* preKeys);    // every frame / 毎フレーム
	void Draw();                                           // every frame / 毎フレーム
	void Reset();                                          // start over (keeps the loaded images) / 最初からやり直す（読み込んだ画像はそのまま）

	// Must match Boss groundY_ / ボスのgroundY_と同じ値にすること
	void SetGroundY(float y) {
		groundY_ = y;
		if (onGround_) y_ = groundY_ - h_ * 0.5f;
	}

	// Where the boss is: the coffee is thrown at this spot. Call every frame.
	// ボスの位置: コーヒーはこの位置に向かって投げられる。毎フレーム呼ぶ。
	void SetAimTarget(float x, float y) {
		aimX_ = x;
		aimY_ = y;
	}

	// ---- Getters (for collision) / ゲッター(当たり判定用) ----
	float GetX() const { return x_; }                      // CENTER / 中心座標
	float GetY() const { return y_; }
	float GetWidth() const { return w_; }
	float GetHeight() const { return h_; }
	bool IsOnGround() const { return onGround_; }

	// Charges left (0 to 3) / 残りのチャージ数（0〜3）
	int GetCharges() const { return charges_; }

	// True once for each throw (used to play the throw sound). Call every frame.
	// 投げるたびに1回だけtrueになる（投げる音を鳴らすのに使う）。毎フレーム呼ぶ。
	bool ConsumeThrowEvent() {
		bool thrown = threwShot_;
		threwShot_ = false;
		return thrown;
	}

	// The coffee mugs in the air (Collision removes the ones that hit the boss).
	// 飛んでいるコーヒーカップ（ボスに当たったものは Collision が消す）。
	std::vector<Shot>& GetShots() { return shots_; }

	// ---- HP / 体力 ----
	void TakeDamage(int damage);                           // call when a boss attack hits / ボスの攻撃が当たったときに呼ぶ
	bool IsDead() const { return hp_ <= 0; }
	bool IsInvincible() const { return invincibleTimer_ > 0; }
	int GetHp() const { return hp_; }
	int GetMaxHp() const { return maxHp_; }

private:
	// ---- Animation sizes: change these if your sprites differ ----
	// ---- アニメーションの設定: スプライトが違う場合はここを変更 ----
	static const int kAnimFrames = 8;          // frames of the run and throw animations / 走る・投げるアニメの枚数
	static const int kIdleFrames = 4;          // frames of the idle animation (each side) / 立ちアニメの枚数（左右それぞれ）
	static const int kDefeatFrames = 8;        // frames of the defeat animation (each side, up to 8) / やられアニメの枚数（左右それぞれ、最大8）
	static const int kDefeatFrameSpeed = 7;    // game frames per defeat frame (bigger = slower) / やられアニメ1コマのフレーム数（大きいほど遅い）
	static const int kIdleFrameSpeed = 10;     // game frames per idle frame (bigger = slower) / 立ちアニメ1コマのフレーム数（大きいほど遅い）
	static const int kShotTypes = 5;           // coffeeCap1, coffeeCap2, Beer, Lipo, Ukon / コーヒー1、コーヒー2、ビール、リポ、ウコン
	static const int kRunFrameSpeed = 5;       // game frames per run frame / 走りアニメ1コマのフレーム数
	static const int kThrowFrameSpeed = 4;     // game frames per throw frame / 投げアニメ1コマのフレーム数
	static const int kThrowReleaseFrame = 4;   // the mug leaves the hand at this throw frame (0-7) / このコマでカップが手を離れる（0〜7）
	static const int kAirFrame = 2;            // run frame shown while jumping / ジャンプ中に表示する走りアニメのコマ
	static const int kSpriteSize = 128;        // one sprite is 128 x 128 / スプライト1枚は128 x 128
	static const int kSpriteFootRow = 122;     // the row of the sprite where the feet are / スプライトの中で足がある行
	static const int kMaxCharges = 3;          // how many throws are stored at most (like bullets) / 溜められる投げの最大数（弾のようなもの）

	// ---- Update steps / 更新の手順 ----
	void HandleMove(const char* keys);
	void HandleJump(const char* keys, const char* preKeys);
	void HandleThrow(const char* keys);
	void SpawnShot();
	void UpdateShots();
	void ApplyGravity();
	void HandleLanding();
	void UpdateCharges();

	// ---- Draw steps / 描画の手順 ----
	void DrawShadow();
	void DrawPlayer();
	void DrawShots();
	void DrawHpBar();
	void DrawCharges();
	void DrawMissingFileWarning();

	// ---- Tuning / 調整用の数値 ----
	float speed_ = 9.0f;           // run speed (pixels per frame) / 走る速さ
	float jumpPower_ = 24.0f;      // start speed of the jump / ジャンプの初速
	float gravity_ = 1.0f;         // pulls down every frame / 毎フレーム下に引く力
	float maxFallSpeed_ = 30.0f;   // fall speed limit / 落下速度の上限
	float cutVelocity_ = 8.0f;     // letting go early cuts the rise to this (short hop) / 早く離すと上昇がこの速さに(小ジャンプ)
	int maxJumps_ = 1;             // set to 2 for a double jump / 2にすると二段ジャンプ

	static const int kInvincibleFrames = 60;   // invincible for 1 second after a hit / 被弾後1秒間は無敵

	// ---- State / 状態 ----
	float x_ = 960.0f;
	float y_ = 1040.0f;            // center / 中心
	float w_ = 60.0f;
	float h_ = 120.0f;
	float velY_ = 0.0f;            // up is negative / 上方向がマイナス
	float groundY_ = 1100.0f;      // floor Y / 床のY座標
	bool onGround_ = true;
	int jumpsUsed_ = 0;

	int facing_ = 1;               // 1 = facing right, -1 = facing left / 1 = 右向き、-1 = 左向き
	bool moving_ = false;          // running this frame / このフレームに走っているか
	int runTimer_ = 0;             // frames spent running (for the run animation) / 走っているフレーム数（走りアニメ用）
	int defeatTimer_ = 0;          // frames since the player was defeated / やられてからのフレーム数
	int idleTimer_ = 0;            // always counting (for the idle animation) / 常にカウント（立ちアニメ用）
	int throwTimer_ = -1;          // frames since the throw started, -1 = not throwing / 投げ始めてからのフレーム数、-1 = 投げていない

	float aimX_ = 960.0f;          // where the boss is / ボスの位置
	float aimY_ = 300.0f;
	std::vector<Shot> shots_;
	bool threwShot_ = false;       // a mug just left the hand / カップが手を離れたところ

	// ---- Charges: every throw uses one, and they come back over time ----
	// ---- チャージ: 投げるたびに1つ使い、時間がたつと回復する ----
	int charges_ = kMaxCharges;            // charges left / 残りのチャージ数
	int chargeType_[kMaxCharges] = {};     // what each charge will throw (0 = coffeeCap1, 1 = coffeeCap2, 2 = Beer), the first one is thrown first / 各チャージが投げるもの。先頭から順に投げる
	int rechargeTimer_ = 0;                // frames spent recharging the next charge / 次のチャージを溜めているフレーム数
	int throwCooldown_ = 0;                // frames to wait before the next throw can start / 次の投げを始められるまでの待ち時間
	int noChargeFlash_ = 0;                // flashes the slots red when N is pressed with no charges / チャージがない時にNを押すと、スロットが赤く点滅
	int pendingType_ = 0;                  // the thing being thrown right now / 今投げているもの

	// ---- HP / 体力 ----
	int hp_ = 150;
	int maxHp_ = 150;
	int invincibleTimer_ = 0;      // frames of invincibility left / 残りの無敵フレーム数

	// ---- Resources (-1 = not loaded, a placeholder is drawn instead) ----
	// ---- リソース(-1 = 未読み込み。代わりに仮の表示を描画) ----
	int texRunLeft_[kAnimFrames];
	int texRunRight_[kAnimFrames];
	int texThrow_[kAnimFrames];
	int texIdleLeft_[kIdleFrames];
	int texIdleRight_[kIdleFrames];
	int texDefeatLeft_[kDefeatFrames];
	int texDefeatRight_[kDefeatFrames];
	bool defeatSheet_[2];          // true = the defeat frames are ONE image, side by side / true = やられのコマが横に並んだ1枚の画像
	int defeatCount_[2];           // how many defeat frames were found (0 = none) / 見つかったやられのコマ数（0 = なし）
	bool idleSheet_[2];            // true = the 4 idle frames are ONE image, side by side (0 = left, 1 = right) / true = 4コマが横に並んだ1枚の画像（0 = 左、1 = 右）
	int texShot_[kShotTypes];
	int shotSrc_[kShotTypes][4];   // the part of each image that is really drawn: x, y, width, height (the empty border is cut off) / 各画像の実際に絵がある部分: x, y, 幅, 高さ（空の余白は切り取る）
};