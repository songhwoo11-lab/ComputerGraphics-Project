#include "OpenGL.h"
#include"Shader.h"
#include"Camera.h"
#include"Mesh.h"
#include"Texture.h"
#include"Font.h"

#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glew32.lib")
#pragma comment(lib, "glfw3.lib")
#pragma comment(lib, "assimp-vc145-mtd.lib")
#pragma comment(lib, "freetype.lib")


class Model { 
public:
	Model() = default;
	Model(std::string_view filename, glm::vec3 pos = glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3 sz = glm::vec3(1.0f), glm::vec3 Color = glm::vec3(0.5f)) : 
		mesh{}, center{ pos }, color{Color}, size{sz},
		pitch{}, yaw{}, roll{}
	{
		mesh.LoadModel(filename);
	}

	void draw(const Shader& shader) const {
		glBufferData(GL_ARRAY_BUFFER, mesh.vertices.size() * sizeof(GLfloat), mesh.vertices.data(), GL_STATIC_DRAW);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, mesh.indices.size() * sizeof(GLuint), mesh.indices.data(), GL_STATIC_DRAW);

		glUniform3fv(glGetUniformLocation(shader.GetShaderID(), "outColor"), 1, glm::value_ptr(color));
		glUniformMatrix4fv(glGetUniformLocation(shader.GetShaderID(), "world"), 1, GL_FALSE, glm::value_ptr(getWorldMat()));

		glDrawElements(GL_TRIANGLES, mesh.indices.size(), GL_UNSIGNED_INT, 0);
	}

	void move(glm::vec3 delta) { center += delta; }
	glm::vec3 getPos() const { return center; }
	void SetPos(glm::vec3 pos) { center = pos; }

	glm::vec3 getsize() const { return size; }
	void SetSize(glm::vec3 newSize) { size = newSize; }

	void rotatePitch(GLfloat delta) { pitch += delta; }
	GLfloat getPitch() const { return pitch; }
	void SetPitch(GLfloat newPth) { pitch = newPth; }

	void rotateYaw(GLfloat delta) { yaw += delta; }
	GLfloat getYaw() const { return yaw; }
	void SetYaw(GLfloat newYaw) { yaw = newYaw; }
		 
private:
 	glm::mat4 getWorldMat() const {
		glm::mat4 worldMat{ glm::mat4(1.0f) };


		worldMat = glm::translate(worldMat, center);
		worldMat = glm::rotate(worldMat, yaw, glm::vec3(0.0f, 1.0f, 0.0f));
		worldMat = glm::rotate(worldMat, pitch, glm::vec3(1.0f, 0.0f, 0.0f));
		worldMat = glm::scale(worldMat, size);

		return worldMat;
	}
	Mesh mesh;
	glm::vec3 center;
	glm::vec3 color;
	glm::vec3 size;
	GLfloat pitch, yaw, roll;
};

class Bullet : public Model {
public:
	Bullet(glm::vec3 pos, glm::vec3 dir, bool isAimed)
		: Model("object\\Sphere.obj", pos, glm::vec3(0.05f), glm::vec3(0.7f)), direct{dir}
	{

		direct = glm::rotate(glm::mat4(1.0f), glm::radians(1.0f), glm::vec3(0.0f, 1.0f, 0.0f)) * glm::vec4(direct, 1.0f);
		static std::random_device rd;
		static std::default_random_engine dre{ rd() };
		static std::uniform_int_distribution rotate{ 0, 20 }, pm{ 0,1 };
		glm::mat4 mat = glm::mat4(1.0f);
		mat = glm::rotate(mat, glm::radians((pm(dre) ? 1 : -1) * rotate(dre) / (isAimed ? 100.f : 10.f)), glm::vec3(0.0f, 1.0f, 0.0f));
		mat = glm::rotate(mat, glm::radians((pm(dre) ? 1 : -1) * rotate(dre) / (isAimed ? 100.f : 10.f)), glm::vec3(1.0f, 0.0f, 0.0f));
		direct = mat * glm::vec4(direct, 1.0f);
	}
	void update() {
		move(direct * 2.f);
	}
private:
	glm::vec3 direct;

};

class ImpactEffect {
public:
	ImpactEffect(
		glm::vec3 position,
		glm::vec3 surfaceNormal,
		bool hitZombie
	)
		: center{ position },
		age{ 0.0f },
		lifetime{ hitZombie ? 0.28f : 0.20f },
		zombieEffect{ hitZombie },
		flash{
			"object\\Sphere.obj",
			position,
			hitZombie
				? glm::vec3(0.35f)
				: glm::vec3(0.30f),
			hitZombie
				? glm::vec3(1.0f, 0.03f, 0.01f)
				: glm::vec3(1.0f, 0.25f, 0.01f)
		}
	{
		static std::random_device rd;
		static std::mt19937 generator(rd());

		std::uniform_real_distribution<float> random(-1.0f, 1.0f);

		glm::vec3 sparkColor =
			hitZombie
			? glm::vec3(1.0f, 0.05f, 0.01f)
			: glm::vec3(1.0f, 0.65f, 0.03f);

		const int sparkCount = hitZombie ? 8 : 6;

		for (int i = 0; i < sparkCount; ++i) {
			glm::vec3 direction(
				random(generator),
				random(generator),
				random(generator)
			);

			if (glm::length(direction) < 0.01f)
				direction = surfaceNormal;

			direction = glm::normalize(direction);

			// 충돌면 안쪽으로 들어가지 않도록 보정
			if (glm::dot(direction, surfaceNormal) < 0.0f)
				direction = -direction;

			// 충돌면 법선 방향으로 튀는 성질 강화
			direction = glm::normalize(
				direction * 0.65f + surfaceNormal * 0.85f
			);

			float speed = hitZombie ? 3.0f : 4.0f;

			sparks.emplace_back(
				"object\\cube.obj",
				position,
				glm::vec3(0.06f, 0.06f, 0.35f),
				sparkColor
			);

			velocities.push_back(direction * speed);


			float yaw = atan2(direction.x, direction.z);

			float horizontalLength = std::sqrt(
				direction.x * direction.x +
				direction.z * direction.z
			);

			float pitch = atan2(direction.y, horizontalLength);

			sparks.back().SetYaw(yaw);
			sparks.back().SetPitch(-pitch);
		}
	}

	void update(float deltaTime) {
		age += deltaTime;

		float ratio = 1.0f - age / lifetime;
		if (ratio < 0.0f)
			ratio = 0.0f;

		// 중앙 불꽃은 빠르게 축소
		float flashSize = (zombieEffect ? 0.35f : 0.30f) * ratio;
		flash.SetSize(glm::vec3(flashSize));
		flash.SetPos(center);

		for (size_t i = 0; i < sparks.size(); ++i) {
			// 중력 적용
			velocities[i].y -= 9.8f * deltaTime;

			sparks[i].move(velocities[i] * deltaTime);

			// 스파크도 시간이 지나면 짧아짐
			float sparkLength = 0.35f * ratio;
			sparks[i].SetSize(
				glm::vec3(0.06f, 0.06f, sparkLength)
			);
		}
	}

	void draw(const Shader& shader) const {
		flash.draw(shader);

		for (const auto& spark : sparks)
			spark.draw(shader);
	}

	bool isDead() const {
		return age >= lifetime;
	}

private:
	glm::vec3 center;
	float age;
	float lifetime;
	bool zombieEffect;

	Model flash;
	std::vector<Model> sparks;
	std::vector<glm::vec3> velocities;
};

struct CollisionHit {
	bool hit = false;
	glm::vec3 position{};
	glm::vec3 normal{};
};

CollisionHit SegmentModelCheck(
	const glm::vec3& start,
	const glm::vec3& end,
	const Model& model
) {
	CollisionHit result;

	glm::vec3 center = model.getPos();
	glm::vec3 half = model.getsize() * 0.5f;

	// 월드 좌표를 모델 로컬 좌표로 변환
	glm::mat4 inverseRotation = glm::rotate(
		glm::mat4(1.0f),
		-model.getYaw(),
		glm::vec3(0.0f, 1.0f, 0.0f)
	);

	glm::vec3 localStart =
		glm::vec3(inverseRotation * glm::vec4(start - center, 1.0f));

	glm::vec3 localEnd =
		glm::vec3(inverseRotation * glm::vec4(end - center, 1.0f));

	glm::vec3 direction = localEnd - localStart;

	float tMin = 0.0f;
	float tMax = 1.0f;

	glm::vec3 localNormal(0.0f);
	const float epsilon = 0.00001f;

	for (int axis = 0; axis < 3; ++axis) {
		float origin = localStart[axis];
		float delta = direction[axis];

		float minValue = -half[axis];
		float maxValue = half[axis];

		if (std::abs(delta) < epsilon) {
			if (origin < minValue || origin > maxValue)
				return result;

			continue;
		}

		float t1 = (minValue - origin) / delta;
		float t2 = (maxValue - origin) / delta;

		glm::vec3 enteringNormal(0.0f);

		if (axis == 0) {
			enteringNormal.x = delta > 0.0f ? -1.0f : 1.0f;
		}
		else if (axis == 1) {
			enteringNormal.y = delta > 0.0f ? -1.0f : 1.0f;
		}
		else {
			enteringNormal.z = delta > 0.0f ? -1.0f : 1.0f;
		}

		if (t1 > t2)
			std::swap(t1, t2);

		if (t1 > tMin) {
			tMin = t1;
			localNormal = enteringNormal;
		}

		tMax = std::min(tMax, t2);

		if (tMin > tMax)
			return result;
	}

	// 충돌 지점 계산
	glm::vec3 localHitPosition =
		localStart + direction * tMin;

	glm::mat4 rotation = glm::rotate(
		glm::mat4(1.0f),
		model.getYaw(),
		glm::vec3(0.0f, 1.0f, 0.0f)
	);

	result.position =
		center + glm::vec3(
			rotation * glm::vec4(localHitPosition, 1.0f)
		);

	// 로컬 법선을 월드 법선으로 변환
	result.normal = glm::normalize(
		glm::vec3(rotation * glm::vec4(localNormal, 0.0f))
	);

	result.hit = true;
	return result;
}
class MuzzleFlash {
public:
	MuzzleFlash(
		glm::vec3 position,
		glm::vec3 direction
	)
		: center{ position },
		direct{ glm::normalize(direction) },
		age{ 0.0f },
		lifetime{ 0.10f },
		flash{
			"object\\Sphere.obj",
			position,
			glm::vec3(0.22f, 0.22f, 0.45f),
			glm::vec3(1.0f, 0.45f, 0.02f)
		}
	{
		static std::random_device rd;
		static std::mt19937 generator(rd());

		std::uniform_real_distribution<float> random(-1.0f, 1.0f);

		// 중앙 불꽃을 총알 진행 방향으로 회전
		setDirectionRotation(flash, direct);

		for (int i = 0; i < 5; ++i) {
			glm::vec3 sparkDirection =
				direct +
				glm::vec3(
					random(generator) * 0.35f,
					random(generator) * 0.35f,
					random(generator) * 0.35f
				);

			if (glm::length(sparkDirection) < 0.01f)
				sparkDirection = direct;

			sparkDirection = glm::normalize(sparkDirection);

			sparks.emplace_back(
				"object\\cube.obj",
				position + direct * 0.15f,
				glm::vec3(0.035f, 0.035f, 0.25f),
				glm::vec3(1.0f, 0.75f, 0.05f)
			);

			velocities.push_back(sparkDirection * 3.0f);

			setDirectionRotation(
				sparks.back(),
				sparkDirection
			);
		}
	}

	void update(float deltaTime, const glm::vec3& currentPosition, 
				const glm::vec3& currentDirection) {
		// 총구가 이동한 거리
		glm::vec3 followDelta = currentPosition - center;

		center = currentPosition;

		if (glm::length(currentDirection) > 0.001f)
			direct = glm::normalize(currentDirection);

		float ratio = 1.0f - age / lifetime;
		if (ratio < 0.0f)
			ratio = 0.0f;

		// 중앙 불꽃은 현재 총구 위치를 따라감
		flash.SetPos(center + direct * 0.12f);

		flash.SetSize(glm::vec3(0.22f * ratio, 0.22f * ratio, 0.45f * ratio));

		setDirectionRotation(flash, direct);

		for (size_t i = 0; i < sparks.size(); ++i) {
			velocities[i] *= 0.92f;

			// 총구 이동 거리 + 스파크 자체 이동
			sparks[i].move(followDelta +velocities[i] * deltaTime);

			float sparkRatio = ratio;

			sparks[i].SetSize(
				glm::vec3(0.035f * sparkRatio, 0.035f * sparkRatio, 0.25f * sparkRatio));
		}

		age += deltaTime;
	}

	void draw(const Shader& shader) const {
		flash.draw(shader);

		for (const auto& spark : sparks)
			spark.draw(shader);
	}

	bool isDead() const {
		return age >= lifetime;
	}

private:
	static void setDirectionRotation(
		Model& model,
		const glm::vec3& direction
	) {
		float yaw = atan2(direction.x, direction.z);

		float horizontalLength = std::sqrt(
			direction.x * direction.x +
			direction.z * direction.z
		);

		float pitch = atan2(direction.y, horizontalLength);

		model.SetYaw(yaw);
		model.SetPitch(-pitch);
	}

	glm::vec3 center;
	glm::vec3 direct;

	float age;
	float lifetime;

	Model flash;
	std::vector<Model> sparks;
	std::vector<glm::vec3> velocities;
};

// 폭파 좀비 폭발 이펙트
class ExplosionEffect {
public:
	ExplosionEffect(glm::vec3 position)
		: center{ position },
		age{ 0.0f },
		lifetime{ 0.45f },
		fireball{
			"object\\Sphere.obj",
			position,
			glm::vec3(1.0f),
			glm::vec3(1.0f, 0.05f, 0.05f)
		}
	{
		static std::random_device rd;
		static std::mt19937 gen(rd());
		std::uniform_real_distribution<float> randDir(-1.0f, 1.0f);
		std::uniform_real_distribution<float> randSpeed(6.0f, 14.0f);

		for (int i = 0; i < 16; ++i) {
			glm::vec3 dir(randDir(gen), std::abs(randDir(gen)) + 0.2f, randDir(gen));
			if (glm::length(dir) < 0.01f) dir = glm::vec3(0.0f, 1.0f, 0.0f);
			dir = glm::normalize(dir);

			sparks.emplace_back(
				"object\\cube.obj",
				position,
				glm::vec3(0.25f, 0.25f, 0.7f),
				glm::vec3(1.0f, 0.15f, 0.05f)
			);
			velocities.push_back(dir * randSpeed(gen));

			float yaw = atan2(dir.x, dir.z);
			float horiz = std::sqrt(dir.x * dir.x + dir.z * dir.z);
			float pitch = atan2(dir.y, horiz);
			sparks.back().SetYaw(yaw);
			sparks.back().SetPitch(-pitch);
		}
	}

	void update(float deltaTime) {
		age += deltaTime;
		float progress = age / lifetime;
		if (progress > 1.0f) progress = 1.0f;

		// 초반에 빠르게 팽창 이후 후반에 축소
		float scale = (progress < 0.35f)
			? (1.0f + (progress / 0.35f) * 5.5f)
			: (6.5f * (1.0f - (progress - 0.35f) / 0.65f));
		if (scale < 0.0f) scale = 0.0f;

		fireball.SetSize(glm::vec3(scale));
		fireball.SetPos(center);

		float ratio = 1.0f - progress;
		for (size_t i = 0; i < sparks.size(); ++i) {
			velocities[i].y -= 15.0f * deltaTime;
			sparks[i].move(velocities[i] * deltaTime);
			sparks[i].SetSize(glm::vec3(0.25f * ratio, 0.25f * ratio, 0.7f * ratio));
		}
	}

	void draw(const Shader& shader) const {
		fireball.draw(shader);
		for (const auto& spark : sparks) spark.draw(shader);
	}

	bool isDead() const { return age >= lifetime; }

private:
	glm::vec3 center;
	float age;
	float lifetime;
	Model fireball;
	std::vector<Model> sparks;
	std::vector<glm::vec3> velocities;
};

class Zombie {
public:
	enum class ZomKind {Common, Bomber, Dog};

	Zombie(glm::vec3 pos, float moveSpeed = 0.05f, ZomKind zk = ZomKind::Common)
		: rootPos{pos.x, 0.0f, pos.z},
		speed{ moveSpeed },
		kind{zk}
	{   
		// 체력
		if (zk == ZomKind::Bomber) maxhp = 150;
		else if (zk == ZomKind::Dog) maxhp = 90;
		else maxhp = 100;
		hp = maxhp;

		glm::vec3 green(0.2f, 0.6f, 0.2f);
		switch (zk) {
		case ZomKind::Common:
		case ZomKind::Bomber:
			// 몸통
			addPart(glm::vec3(0.0f, 2.8f, 0.0f), glm::vec3(1.5f, 2.4f, 1.0f), green);
			// 다리
			addPart(glm::vec3(-0.5f, 1.25f, 0.0f), glm::vec3(0.5f, 0.8f, 0.5f), green); // 왼 다리
			addPart(glm::vec3(-0.5f, 0.45f, 0.0f), glm::vec3(0.5f, 0.8f, 0.5f), green);
			addPart(glm::vec3(0.5f, 1.25f, 0.0f), glm::vec3(0.5f, 0.8f, 0.5f), green);  // 오른 다리
			addPart(glm::vec3(0.5f, 0.45f, 0.0f), glm::vec3(0.5f, 0.8f, 0.5f), green);
			// 팔
			addPart(glm::vec3(-1.0f, 3.7f, -0.5f), glm::vec3(0.5f, 0.5f, 2.0f), green);
			addPart(glm::vec3(1.0f, 3.7f, -0.5f), glm::vec3(0.5f, 0.5f, 2.0f), green);
			// 머리
			addPart(glm::vec3(0.0f, 4.5f, 0.0f), glm::vec3(1.0f), green);
			break;
		case ZomKind::Dog:
			// 몸통
			addPart(glm::vec3(0.0f, 1.5f, 0.0f), glm::vec3(1.6f, 1.0f, 3.0f), green);
			// 다리
			addPart(glm::vec3(-1.0f, 1.35f, 1.0f), glm::vec3(0.4f, 0.9f, 0.4f), green);  // 뒤 왼발
			addPart(glm::vec3(-1.0f, 0.45f, 1.0f), glm::vec3(0.4f, 0.9f, 0.4f), green);
			addPart(glm::vec3(1.0f, 1.35f, 1.0f), glm::vec3(0.4f, 0.9f, 0.4f), green);   // 뒤 오른발
			addPart(glm::vec3(1.0f, 0.45f, 1.0f), glm::vec3(0.4f, 0.9f, 0.4f), green);
			addPart(glm::vec3(-1.0f, 1.35f, -1.0f), glm::vec3(0.4f, 0.9f, 0.4f), green); // 앞 왼발
			addPart(glm::vec3(-1.0f, 0.45f, -1.0f), glm::vec3(0.4f, 0.9f, 0.4f), green);
			addPart(glm::vec3(1.0f, 1.35f, -1.0f), glm::vec3(0.4f, 0.9f, 0.4f), green);  // 앞 오른발
			addPart(glm::vec3(1.0f, 0.45f, -1.0f), glm::vec3(0.4f, 0.9f, 0.4f), green);
			// 머리
			addPart(glm::vec3(0.0f, 2.5f, -1.5f), glm::vec3(1.0f), green);
			break;
		}
	}

	void update(
		const glm::vec3& targetPos,
		float deltaTime = 1.0f / 60.0f
	) {
		// 좀비 사망 애니메이션 (종류 무관, 뒤로 90도 쓰러짐)
		if (dying) {
			deathTimer += deltaTime;

			// 0.6초 동안 90도 뒤로 넘어짐
			float fallProgress = deathTimer / 0.6f;
			if (fallProgress > 1.0f) fallProgress = 1.0f;

			float fallPitch = fallProgress * glm::radians(90.0f);
			glm::mat4 yawRot = glm::rotate(glm::mat4(1.0f), currentYaw, glm::vec3(0.0f, 1.0f, 0.0f));
			glm::mat4 pitchRot = glm::rotate(glm::mat4(1.0f), fallPitch, glm::vec3(1.0f, 0.0f, 0.0f));

			for (size_t i = 0; i < model.size(); ++i) {
				// 바닥(y=0) 기준으로 뒤로 넘어지도록 회전 후 월드 위치 적용
				glm::vec3 fallenOffset = glm::vec3(pitchRot * glm::vec4(offsets[i], 1.0f));
				glm::vec3 rotatedOffset = glm::vec3(yawRot * glm::vec4(fallenOffset, 1.0f));

				// 바닥에 살짝 묻히지 않도록 y 보정
				model[i].SetPos(rootPos + rotatedOffset + glm::vec3(0.0f, 0.3f * fallProgress, 0.0f));
				model[i].SetYaw(currentYaw);
				model[i].SetPitch(fallPitch);
				model[i].SetSize(baseSizes[i]);
			}

			// 넘어진 뒤 0.4초 유지 후(총 1.0초) 제거 완료 처리
			if (deathTimer >= 1.0f) {
				deathFinished = true;
			}
			return;
		}
		if (kind == ZomKind::Bomber && isPrimed) {
			fuseTimer += deltaTime;
			float progress = fuseTimer / 0.7f;
			if (progress > 1.0f) progress = 1.0f;

			// 부풀어 오르는 비율 (최대 1.5배) + 좌우 진동
			float swell = 1.0f + progress * 0.5f;
			float shakeX = sin(fuseTimer * 70.0f) * 0.25f * progress;
			float shakeZ = cos(fuseTimer * 70.0f) * 0.25f * progress;

			for (size_t i = 0; i < model.size(); ++i) {
				model[i].SetPos(rootPos + offsets[i] * swell + glm::vec3(shakeX, 0.0f, shakeZ));
				model[i].SetSize(baseSizes[i] * swell);
			}

			if (fuseTimer >= 0.7f) {
				exploded = true;
			}
			return;
		}
		glm::vec3 startRootPos = rootPos;
		glm::vec3 dir = targetPos - rootPos;
		dir.y = 0.0f;

		float dist = glm::length(dir);
		if (dist > 0.001f) {
			dir = glm::normalize(dir);
		}

		float attackDist = (kind == ZomKind::Dog) ? 2.5f : 1.8f;

		// 이동 및 공격 상태 판정 (deltaTime > 0 일 때만 위치/상태 갱신, 0이면 자세 갱신만)
		if (deltaTime > 0.0f) {
			attacking = false;
			if (dist > attackDist) {
				float moveSpeed = speed * (kind == ZomKind::Dog ? 2.0f : 1.0f);
				rootPos += dir * moveSpeed;
				attackAngle = 0.0f;
				bumpTimer = 0.0f;
			}
			else {
				attacking = true;
				attackAngle += 0.15f;
				if (kind == ZomKind::Common) {
					bumpTimer += deltaTime * 4.5f;
				}
			}
		}

		glm::vec3 actualMove = rootPos - startRootPos; 
		actualMove.y = 0.0f; 
		glm::vec3 faceDir = (glm::length(actualMove) > 0.0001f) ? glm::normalize(actualMove) : dir;

		float desiredYaw = atan2(-faceDir.x, -faceDir.z);
		if (deltaTime > 0.0f) {
			float diff = desiredYaw - currentYaw;
			const float pi = glm::pi<float>();
			const float twoPi = glm::two_pi<float>();
			while (diff > pi) diff -= twoPi;
			while (diff < -pi) diff += twoPi;

			float turnSpeed = 8.0f; // rad/sec
			float maxStep = turnSpeed * deltaTime;
			if (std::abs(diff) <= maxStep) currentYaw = desiredYaw;
			else currentYaw += (diff > 0.0f ? maxStep : -maxStep);
		}
		float yaw = currentYaw;
		glm::mat4 yawRot = glm::rotate(glm::mat4(1.0f), yaw, glm::vec3(0.0f, 1.0f, 0.0f));

		for (size_t i = 0; i < model.size(); ++i) {
			glm::vec3 partOffset = offsets[i];
			float partPitch = 0.0f;

			if (attacking) {
				if (kind == ZomKind::Common || kind == ZomKind::Bomber) {
					// 팔(인덱스 5, 6)을 어깨 기준으로 위아래로 휘두르기
					if (i == 5 || i == 6) {
						float swing = sin(attackAngle) * glm::radians(45.0f);
						partPitch = swing;

						// 어깨 위치(y=3.7, z=0.0)를 축으로 팔 중심 회전
						glm::vec3 shoulder(partOffset.x, 3.7f, 0.0f);
						glm::vec3 rel = partOffset - shoulder;
						glm::mat4 pitchRot = glm::rotate(glm::mat4(1.0f), partPitch, glm::vec3(1.0f, 0.0f, 0.0f));
						partOffset = shoulder + glm::vec3(pitchRot * glm::vec4(rel, 1.0f));
					}
				}
				else if (kind == ZomKind::Dog) {
					// 몸 전체가 앞(-Z)으로 살짝 덮치는 모션
					float lunge = (sin(attackAngle) > 0.0f) ? sin(attackAngle) * 0.8f : 0.0f;
					partOffset.z -= lunge;

					// 머리(인덱스 9) 위아래로 물기 모션
					if (i == 9) {
						partPitch = sin(attackAngle) * glm::radians(25.0f);
					}
				}
			}

			glm::vec3 rotatedOffset = glm::vec3(yawRot * glm::vec4(partOffset, 1.0f));
			model[i].SetPos(rootPos + rotatedOffset);
			model[i].SetYaw(yaw);
			model[i].SetPitch(partPitch);
		}
	}



	void draw(const Shader& shader) const {
		for (const auto& mesh : model) mesh.draw(shader);
	}

	const std::vector<Model>& getParts() const { return model; }
	ZomKind getKind() const { return kind; }
	glm::vec3 getPos() const { return rootPos; }
	bool isAttacking() const { return attacking; }
	// 좀비간 겹침방지
	void addPos(const glm::vec3& delta) { rootPos += delta; }

	// 폭파 좀비 점화/폭발 상태 함수
	void startFuse() { isPrimed = true; }
	bool getIsPrimed() const { return isPrimed; }
	bool hasExploded() const { return exploded; }

	// 체력 및 체력바 위치 관련 함수
	void takeDamage(int dmg) {
		if (dying) return;
		hp -= dmg;
		if (hp <= 0) {
			hp = 0;
			dying = true;
			attacking = false;
			isPrimed = false;
		}
	}
	bool isDead() const { return hp <= 0; }
	bool isDying() const { return dying; }
	bool isDeathFinished() const { return deathFinished; }

	float getHpRatio() const { return static_cast<float>(hp) / maxhp; }
	glm::vec3 getHpBarPos() const {
		float headY = (kind == ZomKind::Dog) ? 3.6f : 5.6f; // 머리 위 높이
		return glm::vec3(rootPos.x, headY, rootPos.z);
	}

private:
	void addPart(glm::vec3 offset, glm::vec3 size, glm::vec3 color) {
		offsets.push_back(offset);
		baseSizes.push_back(size);
		model.emplace_back("Object\\cube.obj", rootPos + offset, size, color);
	}

	glm::vec3 rootPos;
	std::vector < glm::vec3> offsets;
	std::vector<glm::vec3> baseSizes;
	std::vector<Model> model;
	float speed;
	float attackAngle = 0.0f;
	float bumpTimer = 0.0f;
	bool attacking = false;
	bool isPrimed = false;
	float fuseTimer = 0.0f;
	bool exploded = false;
	bool dying = false;
	float deathTimer = 0.0f;
	bool deathFinished = false;
	float currentYaw = 0.0f;
	ZomKind kind;
	int hp = 100;
	int maxhp = 100;
};

class Supply : public Model{
public:
	enum class Kind {None, CampHealth, InjuryTreatment};
	Supply(glm::vec3 pos, glm::vec3 dir)
		: Model("object\\cube.obj", pos, glm::vec3(5.0f), glm::vec3(1.0f)), direct{ dir }
	{ 
		std::random_device rd;
		std::mt19937 dre{ rd() };
		std::uniform_int_distribution ran{1,3};
		auto random = ran(dre);
		if (random == 1) kind = Kind::None;
		else if (random == 2) kind = Kind::CampHealth;
		else kind = Kind::InjuryTreatment;
	}
	void update() {
		move(direct);
		if (getPos().y <= 2.5f) {
			direct = glm::vec3();
			SetPos(glm::vec3(getPos().x, 2.5f, getPos().z));
		}
	}
	Kind getKind() const { return kind; }
private:
	glm::vec3 direct;
	Kind kind;

};

// 전역 변수
namespace {
	Shader shader;
	Texture ak47Text, floorText, bulletText;
	Texture buildingText, campText, zombieText, supplyText;
	Texture barText;
	Texture fireText;
	Texture durabilityText;
	Texture oneText;
	Texture twoText;
	Texture titleText;
	GLuint whiteTex = 0;
	Font font;

	bool timer = true;
	double fps = 60;
	double dtime = 1 / fps;

	bool isPerspective = true;

	int playerInfection = 0;
	int maxInfection = 100;

	bool isInfectedGameOver = false;
	double infectedGameOverTime = 0.0;

	bool StartScreen = true;
	Font titleFont;

	enum class InjuryState { Normal, Minor, Severe, Critical };
	InjuryState playerInjury = InjuryState::Normal;
	double lastBleedTime = 0.0; // 초당 HP 자동 감소 타이머
	int injuryTreatCount = 1;
	int campRepairCount = 0;

	// 웨이브 시스템(8웨이브)
	struct WaveInfo {
		int common;
		int bomber;
		int dog;
	};

	constexpr int MAX_WAVE = 8;
	const WaveInfo waveTable[MAX_WAVE] = {
		{  4,  3, 1 }, // Wave 1
		{  5,  4, 1 }, // Wave 2
		{  6,  5, 2 }, // Wave 3
		{  7,  6, 2 }, // Wave 4
		{  8,  7, 3 }, // Wave 5
		{ 10,  8, 3 }, // Wave 6
		{ 13,  9, 4 }, // Wave 7
		{ 15, 10, 5 }, // Wave 8
	};

	int currentWave = 1;
	bool waitingNextWave = false;
	double waveClearTime = 0.0;
	constexpr double waveInterval = 3.0; // 웨이브 클리어 후 다음 웨이브까지 대기 시간(초)
	double supplyDropNoticeTime = -100.0;
	int supplyDropNoticeWave = 0;
	double waveStartNoticeTime = -100.0;
	int waveStartNoticeWave = 0;

	int baseHP = 300;
	int maxBaseHP = 300;

	double lasthittime = 0.0;
	double hitcooltime = 1.0;

	double lastBaseHitTime = 0.0;
	double lastZombieAmbientTime = 0.0;
	constexpr float zombieDetectRange = 25.0f; // 플레이어 인식 거리
	constexpr float Mincampbackz = -42.5f; // 캠프 뒤쪽 경계(좀비/오브젝트용)
	constexpr float playerMinZ = 42.5f;    // 플레이어 전진 제한(캠프 쪽으로 너무 내려가지 못하게)

	glm::vec3 lightVec = glm::normalize(glm::vec3(1.0f, 1.0f, 0.0f));

	Model ak47;
	Model playerbody;
	glm::vec3 aniPos = glm::vec3();
	glm::vec3 pos = glm::vec3(-0.8, -0.6, 1.6);
	int magazine = 30; // 잔탄 수
	int totalMagazine = 180; // 남은 탄환 수
	bool isAimed = false; // 조준(우클릭을 누르고 있으면 조준 상태가 되어 탄착군이 모아지도록 함)

	// 마우스 커서 움직임
	bool MouseEntered = false;
	double lastX, lastY;

	float frontState, leftState;
	constexpr float meterpersec = 5.56f;
	constexpr float pixelpermeter = 120/1000.f;
	constexpr float pixelpersec = pixelpermeter * meterpersec;

	// 점프 구현하기
	bool isJump = false;
	float delta = 0.0f;

	// 총 애니메이션
	bool shooting = false; // 총 사격모션
	bool reload = false; // 총 장전 모션
	float reloadTime = 3.0f; // 장전 시간
	float reloadFirstTime = 0.0f;

	std::vector<Bullet> bullets;
	std::vector<Model> buildings;
	std::vector<Model> camps;
	std::vector<Zombie> zombies;
	std::vector<Supply> supplies;

	bool isColliSupply = false;
	int supplyIdx = -1;

	// 총알 피격 이펙트
	std::vector<ImpactEffect> impactEffects;
	// 총알 발사 이펙트
	std::vector<MuzzleFlash> muzzleFlashes;
	// 폭파 좀비 폭발 이펙트
	std::vector<ExplosionEffect> explosionEffects;
}

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")
#endif

namespace SoundSys {
	inline void playEffect(const std::string& filePath, const std::string& alias) {
#ifdef _WIN32
		std::string closeCmd = "close " + alias;
		mciSendStringA(closeCmd.c_str(), nullptr, 0, nullptr);

		std::string openCmd = "open \"" + filePath + "\" type mpegvideo alias " + alias;
		if (mciSendStringA(openCmd.c_str(), nullptr, 0, nullptr) == 0) {
			std::string playCmd = "play " + alias + " from 0";
			mciSendStringA(playCmd.c_str(), nullptr, 0, nullptr);
		}
#endif
	}

	inline void playBGM(const std::string& filePath, const std::string& alias = "bgm") {
#ifdef _WIN32
		std::string closeCmd = "close " + alias;
		mciSendStringA(closeCmd.c_str(), nullptr, 0, nullptr);

		std::string openCmd = "open \"" + filePath + "\" type mpegvideo alias " + alias;
		if (mciSendStringA(openCmd.c_str(), nullptr, 0, nullptr) == 0) {
			std::string playCmd = "play " + alias + " from 0 repeat";
			mciSendStringA(playCmd.c_str(), nullptr, 0, nullptr);
		}
#endif
	}

	inline void stopAlias(const std::string& alias) {
#ifdef _WIN32
		std::string stopCmd = "stop " + alias;
		mciSendStringA(stopCmd.c_str(), nullptr, 0, nullptr);

		std::string closeCmd = "close " + alias;
		mciSendStringA(closeCmd.c_str(), nullptr, 0, nullptr);
#endif
	}
}

// 함수들
namespace {
	void drawUI(const Shader& shader, float width, float height, float x, float y)
	{
		glDisable(GL_CULL_FACE);
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glm::vec3 color = glm::vec3(1.0f, 1.0f, 1.0f);
		GLfloat vertices[] = {
			x - width, y + height, 0.0f, 0.0f,0.0f,1.0f, 0.0f,0.0f,
			x - width, y - height, 0.0f, 0.0f,0.0f,1.0f, 0.0f,1.0f,
			x + width, y - height, 0.0f, 0.0f,0.0f,1.0f, 1.0f,1.0f,
			x + width, y + height, 0.0f, 0.0f,0.0f,1.0f, 1.0f,0.0f,
		};
		GLuint indices[] = {
			0,1,2,
			0,2,3,
		};
		glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

		glUniform3fv(glGetUniformLocation(shader.GetShaderID(), "outColor"), 1, glm::value_ptr(color));
		glUniformMatrix4fv(glGetUniformLocation(shader.GetShaderID(), "world"), 1, GL_FALSE, glm::value_ptr(glm::mat4(1.0f)));

		glDrawElements(GL_TRIANGLES, sizeof(indices) / sizeof(GLuint), GL_UNSIGNED_INT, 0);
		glEnable(GL_CULL_FACE);
	}

	void drawZombieHpBar(const Shader& shader, const glm::vec3& barPos, const glm::vec3& camPos, float hpRatio) {
		glDisable(GL_CULL_FACE);
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

		float yaw = atan2(camPos.x - barPos.x, camPos.z - barPos.z);
		glm::mat4 baseMat = glm::translate(glm::mat4(1.0f), barPos);
		baseMat = glm::rotate(baseMat, yaw, glm::vec3(0.0f, 1.0f, 0.0f));

		float barW = 2.0f;  // 체력바 가로 크기
		float barH = 0.35f; // 체력바 세로 크기

		GLuint indices[] = { 0, 1, 2, 0, 2, 3 };
		glUniform1i(glGetUniformLocation(shader.GetShaderID(), "isText"), true);

		// 체력 게이지
		if (hpRatio > 0.0f) {
			float innerW = barW * 0.92f;
			float innerH = barH * 0.55f;
			float leftX = -innerW * 0.5f;
			float rightX = leftX + innerW * hpRatio;

			GLfloat fillVerts[] = {
				leftX,  innerH * 0.5f, 0.01f,  0.0f, 0.0f, 1.0f,  0.0f, 1.0f,
				leftX, -innerH * 0.5f, 0.01f,  0.0f, 0.0f, 1.0f,  0.0f, 0.0f,
				rightX,-innerH * 0.5f, 0.01f,  0.0f, 0.0f, 1.0f,  1.0f, 0.0f,
				rightX, innerH * 0.5f, 0.01f,  0.0f, 0.0f, 1.0f,  1.0f, 1.0f,
			};

			glBindTexture(GL_TEXTURE_2D, whiteTex);
			glBufferData(GL_ARRAY_BUFFER, sizeof(fillVerts), fillVerts, GL_STATIC_DRAW);
			glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

			glUniform3fv(glGetUniformLocation(shader.GetShaderID(), "outColor"), 1, glm::value_ptr(glm::vec3(1.0f, 0.1f, 0.1f)));
			glUniformMatrix4fv(glGetUniformLocation(shader.GetShaderID(), "world"), 1, GL_FALSE, glm::value_ptr(baseMat));
			glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
		}

		// bar.png 테두리 프레임
		GLfloat frameVerts[] = {
			-barW * 0.5f,  barH * 0.5f, 0.00f,  0.0f, 0.0f, 1.0f,  0.0f, 1.0f,
			-barW * 0.5f, -barH * 0.5f, 0.00f,  0.0f, 0.0f, 1.0f,  0.0f, 0.0f,
			 barW * 0.5f, -barH * 0.5f, 0.00f,  0.0f, 0.0f, 1.0f,  1.0f, 0.0f,
			 barW * 0.5f,  barH * 0.5f, 0.00f,  0.0f, 0.0f, 1.0f,  1.0f, 1.0f,
		};

		barText.BindTexture();
		glBufferData(GL_ARRAY_BUFFER, sizeof(frameVerts), frameVerts, GL_STATIC_DRAW);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

		glUniform3fv(glGetUniformLocation(shader.GetShaderID(), "outColor"), 1, glm::value_ptr(glm::vec3(1.0f, 1.0f, 1.0f)));
		glUniformMatrix4fv(glGetUniformLocation(shader.GetShaderID(), "world"), 1, GL_FALSE, glm::value_ptr(baseMat));
		glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

		glUniform1i(glGetUniformLocation(shader.GetShaderID(), "isText"), false);

		glDisable(GL_BLEND);
		glEnable(GL_CULL_FACE);
	}

	void drawCrosshair(const Shader& shader, float cx, float cy, bool aimed) {
		glBindTexture(GL_TEXTURE_2D, whiteTex);

		float gap = aimed ? 4.0f : 10.0f; // 우클릭 조준 시 간격 축소
		float len = 6.0f;                 // 선 길이의 절반
		float thick = 1.2f;               // 선 두께의 절반

		drawUI(shader, 1.5f, 1.5f, cx, cy);               // 중앙 점
		drawUI(shader, thick, len, cx, cy + gap + len);   // 위쪽 선
		drawUI(shader, thick, len, cx, cy - gap - len);   // 아래쪽 선
		drawUI(shader, len, thick, cx - gap - len, cy);   // 왼쪽 선
		drawUI(shader, len, thick, cx + gap + len, cy);   // 오른쪽 선
	}

	void drawBaseDurabilityBar(const Shader& shader, float cx, float cy, float barW, float barH, float hpRatio) {
		glDisable(GL_CULL_FACE);
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

		glUniformMatrix4fv(glGetUniformLocation(shader.GetShaderID(), "world"), 1, GL_FALSE, glm::value_ptr(glm::mat4(1.0f)));
		glUniform1i(glGetUniformLocation(shader.GetShaderID(), "isText"), true);

		GLuint indices[] = { 0, 1, 2, 0, 2, 3 };

		// 안쪽 내구도 게이지 
		if (hpRatio > 0.0f) {
			float innerW = barW * 0.86f;
			float innerH = barH * 0.28f;
			float leftX = cx - innerW * 0.5f;
			float rightX = leftX + innerW * hpRatio;

			GLfloat fillVerts[] = {
				leftX,  cy + innerH * 0.5f, 0.0f,  0.0f, 0.0f, 1.0f,  0.0f, 1.0f,
				leftX,  cy - innerH * 0.5f, 0.0f,  0.0f, 0.0f, 1.0f,  0.0f, 0.0f,
				rightX, cy - innerH * 0.5f, 0.0f,  0.0f, 0.0f, 1.0f,  1.0f, 0.0f,
				rightX, cy + innerH * 0.5f, 0.0f,  0.0f, 0.0f, 1.0f,  1.0f, 1.0f,
			};

			glBindTexture(GL_TEXTURE_2D, whiteTex);
			glBufferData(GL_ARRAY_BUFFER, sizeof(fillVerts), fillVerts, GL_STATIC_DRAW);
			glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

			// 빨간색 게이지
			glUniform3fv(glGetUniformLocation(shader.GetShaderID(), "outColor"), 1, glm::value_ptr(glm::vec3(0.9f, 0.15f, 0.15f)));
			glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
		}

		// durability.png 테두리 프레임
		GLfloat frameVerts[] = {
			cx - barW * 0.5f, cy + barH * 0.5f, 0.0f,  0.0f, 0.0f, 1.0f,  0.0f, 0.0f,
			cx - barW * 0.5f, cy - barH * 0.5f, 0.0f,  0.0f, 0.0f, 1.0f,  0.0f, 1.0f,
			cx + barW * 0.5f, cy - barH * 0.5f, 0.0f,  0.0f, 0.0f, 1.0f,  1.0f, 1.0f,
			cx + barW * 0.5f, cy + barH * 0.5f, 0.0f,  0.0f, 0.0f, 1.0f,  1.0f, 0.0f,
		};

		durabilityText.BindTexture();
		glBufferData(GL_ARRAY_BUFFER, sizeof(frameVerts), frameVerts, GL_STATIC_DRAW);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

		glUniform1i(glGetUniformLocation(shader.GetShaderID(), "removeWhite"), true);

		glUniform3fv(glGetUniformLocation(shader.GetShaderID(), "outColor"), 1, glm::value_ptr(glm::vec3(1.0f, 1.0f, 1.0f)));
		glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

		glUniform1i(glGetUniformLocation(shader.GetShaderID(), "removeWhite"), false);

		glDisable(GL_BLEND);
		glEnable(GL_CULL_FACE);
	}

	void drawFloor(const Shader& shader, float size = 50.0f) {
		if (size < 50.f) size = 50.f;
		static glm::vec3 color = glm::vec3(0.0f, 1.0f, 0.0f);
		GLfloat vertices[] = {
			size, 0.0f, size, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
			size, 0.0f, -size, 0.0f, 1.0f, 0.0f, size / 16, 0.0f,
			-size, 0.0f, -size, 0.0f, 1.0f, 0.0f, size / 16, size / 16,
			-size, 0.0f, size, 0.0f, 1.0f, 0.0f, 0.0f, size / 16,
		};
		GLuint indices[] = {
			0,1,2,
			0,2,3,
		};
		glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

		glUniform3fv(glGetUniformLocation(shader.GetShaderID(), "outColor"), 1, glm::value_ptr(color));
		glUniformMatrix4fv(glGetUniformLocation(shader.GetShaderID(), "world"), 1, GL_FALSE, glm::value_ptr(glm::mat4(1.0f)));

		glDrawElements(GL_TRIANGLES, sizeof(indices) / sizeof(GLuint), GL_UNSIGNED_INT, 0);
	}

	glm::vec3 getAk47pos(glm::vec3 eye, glm::vec3 delta = glm::vec3()) {
		glm::mat4 mat = glm::mat4(1.0f);
		mat = glm::rotate(mat, ak47.getYaw(), glm::vec3(0.0f, 1.0f, 0.0f));
		mat = glm::rotate(mat, ak47.getPitch(), glm::vec3(1.0f, 0.0f, 0.0f));
		return eye + glm::vec3(mat * glm::vec4(pos + aniPos + delta, 1.0f));
	}

	std::u32string ascii_to_u32(const std::string& ascii) {
		return std::u32string(ascii.begin(), ascii.end()); // 아스키에서 u32로
	}

	bool CollidModelCheck(const glm::vec3& playerPos, const Model& model, float radius = 1.5f) {
		glm::vec3 diff = playerPos - model.getPos();

		float c = cos(-model.getYaw());
		float s = sin(-model.getYaw());

		float localX = diff.x * c + diff.z * s;
		float localZ = -diff.x * s + diff.z * c;

		glm::vec3 half = model.getsize() * 0.5f;

		if (playerPos.y < model.getPos().y - half.y || playerPos.y > model.getPos().y + half.y + 4.0f) {
			return false;
		}

		float closestX = localX;
		if (closestX < -half.x) closestX = -half.x;
		else if (closestX > half.x) closestX = half.x;

		float closestZ = localZ;
		if (closestZ < -half.z) closestZ = -half.z;
		else if (closestZ > half.z) closestZ = half.z;

		float dx = localX - closestX;
		float dz = localZ - closestZ;

		return (dx * dx + dz * dz) < (radius * radius);
	}

	bool checkCollision(const glm::vec3& pos) {
		for (const auto& building : buildings) {
			if (CollidModelCheck(pos, building)) return true;
		}
		for (const auto& camp : camps) {
			if (CollidModelCheck(pos, camp)) return true;
		}
		
		return false;
	}

	glm::vec3 getClosestCampPoint(const glm::vec3& zombiePos, const Model& camp) {
		glm::vec3 campPos = camp.getPos();
		glm::vec3 half = camp.getsize() * 0.5f;

		float closestX = zombiePos.x;
		if (closestX < campPos.x - half.x) closestX = campPos.x - half.x;
		else if (closestX > campPos.x + half.x) closestX = campPos.x + half.x;

		float closestZ = zombiePos.z;
		if (closestZ < campPos.z - half.z) closestZ = campPos.z - half.z;
		else if (closestZ > campPos.z + half.z) closestZ = campPos.z + half.z;

		return glm::vec3(closestX, 0.0f, closestZ);
	}

	// 좀비 종류별 확률 부상 적용
	void applyZombieInjury(Zombie::ZomKind kind) {
		static std::random_device rd;
		static std::mt19937 gen(rd());
		static std::uniform_int_distribution<int> dist(1, 100);
		int roll = dist(gen);

		InjuryState newInjury = InjuryState::Normal;

		if (kind == Zombie::ZomKind::Common) {
			// 일반 좀비: 경미 75%, 중상 25%
			newInjury = (roll <= 75) ? InjuryState::Minor : InjuryState::Severe;
		}
		else if (kind == Zombie::ZomKind::Bomber) {
			// 폭파 좀비: 중상 80%, 치명상 20%
			newInjury = (roll <= 80) ? InjuryState::Severe : InjuryState::Critical;
		}
		else if (kind == Zombie::ZomKind::Dog) {
			// 사족 보행 좀비: 경미 50%, 중상 40%, 치명상 10%
			if (roll <= 50) newInjury = InjuryState::Minor;
			else if (roll <= 90) newInjury = InjuryState::Severe;
			else newInjury = InjuryState::Critical;
		}

		// 기존 부상보다 더 심하면 갱신
		if (static_cast<int>(newInjury) > static_cast<int>(playerInjury)) {
			if (playerInjury == InjuryState::Normal) {
				lastBleedTime = glfwGetTime(); // 처음 부상 시 1초 타이머 시작
			}
			playerInjury = newInjury;

			// 중상이 되면 즉시 정조준 해제
			if (playerInjury == InjuryState::Severe) {
				isAimed = false;
			}
		}
	}

	std::string getInjuryText() {
		switch (playerInjury) {
		case InjuryState::Minor:    return "Minor";
		case InjuryState::Severe:   return "Severe";
		case InjuryState::Critical: return "Critical";
		default:                    return "Normal";
		}
	}

	// 웨이브 별 좀비 스폰
	void spawnWave(int wave) {
		if (wave < 1 || wave > MAX_WAVE) return;

		static std::random_device rd;
		static std::mt19937 gen(rd());
		// 기존 출발 위치(z = 150~170) 주변 구역
		std::uniform_real_distribution<float> distX(-45.0f, 45.0f);
		std::uniform_real_distribution<float> distZ(145.0f, 195.0f);

		auto findNonOverlappingPos = [&]() -> glm::vec3 {
			constexpr float minSpawnDist = 5.5f;
			for (int attempt = 0; attempt < 50; ++attempt) {
				glm::vec3 candidate(distX(gen), 2.5f, distZ(gen));
				bool overlap = false;

				for (const auto& z : zombies) {
					glm::vec3 diff = candidate - z.getPos();
					diff.y = 0.0f;
					if (glm::length(diff) < minSpawnDist) {
						overlap = true;
						break;
					}
				}
				if (!overlap) return candidate;
			}
			// 50회 시도 후 자리가 없으면 약간 더 뒤쪽에 배치
			return glm::vec3(distX(gen), 2.5f, 200.0f);
			};

		const WaveInfo& info = waveTable[wave - 1];

		for (int i = 0; i < info.common; ++i)
			zombies.emplace_back(findNonOverlappingPos(), 0.08f, Zombie::ZomKind::Common);

		for (int i = 0; i < info.bomber; ++i)
			zombies.emplace_back(findNonOverlappingPos(), 0.11f, Zombie::ZomKind::Bomber);

		for (int i = 0; i < info.dog; ++i)
			zombies.emplace_back(findNonOverlappingPos(), 0.15f, Zombie::ZomKind::Dog);

		std::cout << "=== Wave " << wave << " 시작! (총 " << zombies.size() << "마리) ===\n";
		SoundSys::playEffect("sound\\wave_start.mp3", "wave_start");
		waveStartNoticeTime = glfwGetTime();
		waveStartNoticeWave = wave;
	}

	// 이동 중 좀비끼리 겹치지 않도록 밀어내기
	void separateZombies() {
		constexpr float minDist = 3.5f; // 좀비 간 최소 유지 거리

		for (size_t i = 0; i < zombies.size(); ++i) {
			if (zombies[i].isDying()) continue;
			for (size_t j = i + 1; j < zombies.size(); ++j) {
				if (zombies[j].isDying()) continue; 
				glm::vec3 diff = zombies[i].getPos() - zombies[j].getPos();
				diff.y = 0.0f;
				float dist = glm::length(diff);

				if (dist < minDist) {
					glm::vec3 pushDir = (dist > 0.001f) ? (diff / dist) : glm::vec3(1.0f, 0.0f, 0.0f);
					float pushAmount = (minDist - dist) * 0.5f;

					zombies[i].addPos(pushDir * pushAmount);
					zombies[j].addPos(-pushDir * pushAmount);
				}
			}
		}
	}
}



void OpenGL::SetBuffer()
{
	glGenVertexArrays(1, &VAO);
	glBindVertexArray(VAO);

	glGenBuffers(1, &VBO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);

	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);

	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
	glEnableVertexAttribArray(2);

	glGenBuffers(1, &EBO);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
}

void OpenGL::resetGameState() {
	playerInfection = 0;
	isInfectedGameOver = false;
	infectedGameOverTime = 0.0;

	playerInjury = InjuryState::Normal;
	lastBleedTime = 0.0;
	injuryTreatCount = 1;
	campRepairCount = 1;

	baseHP = maxBaseHP;
	lasthittime = 0.0;
	lastBaseHitTime = 0.0;
	lastZombieAmbientTime = 0.0;

	magazine = 30;
	totalMagazine = 180;
	isAimed = false;
	shooting = false;
	reload = false;
	aniPos = glm::vec3();

	frontState = 0.0f;
	leftState = 0.0f;
	isJump = false;
	delta = 0.0f;

	bullets.clear();
	zombies.clear();
	supplies.clear();
	impactEffects.clear();
	muzzleFlashes.clear();
	explosionEffects.clear();

	isColliSupply = false;
	supplyIdx = -1;
	waitingNextWave = false;
	waveClearTime = 0.0;
	supplyDropNoticeTime = -100.0;
	supplyDropNoticeWave = 0;
	waveStartNoticeTime = -100.0;
	waveStartNoticeWave = 0;

	if (pCamera) {
		pCamera->eye = glm::vec3(0.0f, 4.0f, 0.0f);
		pCamera->yaw = 0.0f;
		pCamera->pitch = 0.0f;
	}
	ak47.SetPitch(0.0f);
	ak47.SetYaw(0.0f);

	currentWave = 1;
	spawnWave(currentWave);
}

void OpenGL::returnToStartScreen() {
	StartScreen = true;
	shooting = false;
	isAimed = false;
	MouseEntered = false;
	SoundSys::stopAlias("game_bgm");
	if (window) {
		glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
	}
}

void OpenGL::startPractice()
{
	shader = Shader("vertex.glsl", "fragment.glsl");
	ak47Text = Texture("image\\ak47.png");
	floorText = Texture("image\\stonefloor.png");
	bulletText = Texture("image\\bullet.png");
	buildingText = Texture("image\\building.png");
	campText = Texture("image\\camp.png");
	zombieText = Texture("image\\zombie.png");
	supplyText = Texture("image\\supply.png");
	barText = Texture("image\\bar.png");
	fireText = Texture("image\\fire.png");
	durabilityText = Texture("image\\durability.png");
	oneText = Texture("image\\one.png");
	twoText = Texture("image\\two.png");
	titleText = Texture("image\\title.jpg");
	
	unsigned char whitePixel[4] = { 255, 255, 255, 255 };
	glGenTextures(1, &whiteTex);
	glBindTexture(GL_TEXTURE_2D, whiteTex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, whitePixel);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	font = Font("C:\\Windows\\Fonts\\HMKMRHD.TTF");
	titleFont = Font("C:\\Windows\\Fonts\\STENCIL.TTF");

	EnableState(GL_DEPTH_TEST);
	EnableState(GL_CULL_FACE);
	pCamera = std::make_unique<Camera>(Camera(glm::vec3(0.0, 4.0, 0.0)));

	ak47 = Model("Object\\ak47.obj", pCamera->eye + pos, glm::vec3(1.0f));
	playerbody = Model("Object\\cube.obj", glm::vec3(0.0f, 2.0f, 0.0f), glm::vec3(1.5f, 4.0f, 1.5f));

	// 폐건물
	buildings.emplace_back("Object\\cube.obj", glm::vec3(-45.0f, 15.0f, 60.0f), glm::vec3(16.0f, 30.0f, 16.0f));
	buildings.back().SetYaw(glm::radians(25.0f));

	buildings.emplace_back("Object\\cube.obj", glm::vec3(45.0f, 20.0f, 75.0f), glm::vec3(20.0f, 40.0f, 18.0f));
	buildings.back().SetYaw(glm::radians(-15.0f));

	buildings.emplace_back("Object\\cube.obj", glm::vec3(-20.0f, 12.5f, 110.0f), glm::vec3(18.0f, 25.0f, 14.0f));
	buildings.back().SetYaw(glm::radians(45.0f));

	buildings.emplace_back("Object\\cube.obj", glm::vec3(25.0f, 17.5f, 125.0f), glm::vec3(16.0f, 35.0f, 16.0f));
	buildings.back().SetYaw(glm::radians(-30.0f));
	
	// 캠프
	camps.emplace_back("Object\\cube.obj", glm::vec3(0.0f, 18.0f, -30.0f), glm::vec3(180.0f, 36.0f, 25.0f));
	camps.back().SetYaw(glm::radians(0.0f));

	// 웨이브
	StartScreen = true;
	currentWave = 1;
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
}

void OpenGL::mainloop() {
	while (!glfwWindowShouldClose(window)) {
		if (timer) Timer(dtime);
		update();
		rendering();

		glfwPollEvents();
	}
}


// 렌더링 함수
void OpenGL::rendering() {
	glClearColor(0.5f, 0.5f, 0.9f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	shader.UseProgram();
	glActiveTexture(GL_TEXTURE0);

	glUniform3fv(glGetUniformLocation(shader.GetShaderID(), "viewPos"), 1, glm::value_ptr(pCamera->eye));
	glUniform3fv(glGetUniformLocation(shader.GetShaderID(), "lightColor"), 1, glm::value_ptr(glm::vec3(0.5f)));
	glUniform3fv(glGetUniformLocation(shader.GetShaderID(), "lightVec"), 1, glm::value_ptr(lightVec));
	glUniform1i(glGetUniformLocation(shader.GetShaderID(), "isText"), false);

	glUniformMatrix4fv(glGetUniformLocation(shader.GetShaderID(), "projection"), 1, GL_FALSE, glm::value_ptr(projection));
	glUniformMatrix4fv(glGetUniformLocation(shader.GetShaderID(), "view"), 1, GL_FALSE, glm::value_ptr(pCamera->getViewMatrix()));

	// 그리기
	floorText.BindTexture();
	drawFloor(shader, 1024);

	buildingText.BindTexture();
	for (const auto& building : buildings) building.draw(shader);

	supplyText.BindTexture();
	for (const auto& supply : supplies) supply.draw(shader);
	

	campText.BindTexture();
	for (const auto& camp : camps) camp.draw(shader);

	zombieText.BindTexture();
	for (const auto& zombie : zombies) zombie.draw(shader);

	for (const auto& zombie : zombies) {
		if (!zombie.isDying()) {
			drawZombieHpBar(shader, zombie.getHpBarPos(), pCamera->eye, zombie.getHpRatio());
		}
	}

	ak47Text.BindTexture();
	ak47.draw(shader);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	fireText.BindTexture();

	glUniform1i(glGetUniformLocation(shader.GetShaderID(), "isText"), true);
	for (const auto& exp : explosionEffects) exp.draw(shader);
	glUniform1i(glGetUniformLocation(shader.GetShaderID(), "isText"), false);

	for (const auto& muzzleFlash : muzzleFlashes) muzzleFlash.draw(shader);
	glDisable(GL_BLEND);

	bulletText.BindTexture();
	for (const auto& bullet : bullets) bullet.draw(shader);
	for (const auto& effect : impactEffects) effect.draw(shader);

	glUniform1i(glGetUniformLocation(shader.GetShaderID(), "ourTexture"), 0);

	glUniformMatrix4fv(glGetUniformLocation(shader.GetShaderID(), "projection"), 1, GL_FALSE, glm::value_ptr(ortho));
	glUniformMatrix4fv(glGetUniformLocation(shader.GetShaderID(), "view"), 1, GL_FALSE, glm::value_ptr(glm::mat4(1.0f)));
	glUniformMatrix4fv(glGetUniformLocation(shader.GetShaderID(), "world"), 1, GL_FALSE, glm::value_ptr(glm::mat4(1.0f)));
	// 2D UI, 텍스트 출력

	glDisable(GL_DEPTH_TEST);

	// isText를 true로 설정 조명 영향 없이 원본 투명 PNG 출력
	glUniform1i(glGetUniformLocation(shader.GetShaderID(), "isText"), true);
	drawCrosshair(shader, width / 2.0f, height / 2.0f, isAimed);

	float baseHpRatio = static_cast<float>(baseHP) / maxBaseHP;
	drawBaseDurabilityBar(shader, 180.0f, 85.0f, 320.0f, 95.0f, baseHpRatio);

	glDisable(GL_BLEND);

	if(reload) font.RenderText(shader, ascii_to_u32("reloading..."), 0, 50, 0.5, glm::vec3(1.0f, 1.0f, 1.0f));
	if(isColliSupply)font.RenderText(shader, ascii_to_u32("Press F to interact supply"), width / 2 - 80, 200, 0.2, glm::vec3(0.2f, 0.2f, 1.0f));
	font.RenderText(shader, ascii_to_u32("ammo: " + std::to_string(magazine)+ "/"+std::to_string(totalMagazine)), 0, 0, 0.5, glm::vec3(1.0f, 1.0f, 1.0f));

	// 플레이어 감염도, 부상 상태, 아이템 보유량 UI
	glm::vec3 statusColor = (playerInjury == InjuryState::Normal) ? glm::vec3(0.2f, 1.0f, 0.2f) : glm::vec3(1.0f, 0.2f, 0.2f);
	font.RenderText(shader, ascii_to_u32("Infection: " + std::to_string(playerInfection) + "%"), 0, 145, 0.4, glm::vec3(1.0f, 1.0f, 1.0f));
	font.RenderText(shader, ascii_to_u32("Status: " + getInjuryText()), 0, 180, 0.35, statusColor);
	oneText.BindTexture();
	drawUI(shader, 25, 25, 40, (float)height - 35.0f);
	twoText.BindTexture();
	drawUI(shader, 25, 25, 40, (float)height - 75.0f);
	font.RenderText(shader, ascii_to_u32("[1]: " + std::to_string(campRepairCount)), 70, (float)height - 35.0f, 0.35, glm::vec3(0.7f, 1.0f, 0.7f));
	font.RenderText(shader, ascii_to_u32("[2]: " + std::to_string(injuryTreatCount)), 70, (float)height - 75.0f, 0.35, glm::vec3(0.7f, 1.0f, 0.7f));

	font.RenderText(shader, ascii_to_u32("Wave: " + std::to_string(currentWave) + "/" + std::to_string(MAX_WAVE) + " (Zombies: " + std::to_string(zombies.size()) + ")"), 0, 215, 0.35, glm::vec3(1.0f, 1.0f, 0.2f));
	if (waitingNextWave) {
		font.RenderText(shader, ascii_to_u32("Next Wave Incoming..."), width / 2 - 120, height / 2 + 60, 0.4, glm::vec3(1.0f, 0.8f, 0.2f));
	}
	if (glfwGetTime() - waveStartNoticeTime <= 2.0) {
		std::string waveMsg = "Wave " + std::to_string(waveStartNoticeWave) + " Start!";
		font.RenderText(shader, ascii_to_u32(waveMsg), width / 2 - 100, height / 2 + 100, 0.45, glm::vec3(1.0f, 0.9f, 0.2f));
	}
	if (glfwGetTime() - supplyDropNoticeTime <= 2.5) {
		font.RenderText(shader, ascii_to_u32("Supply Drop!"), width / 2 - 90, height / 2 + 20, 0.45, glm::vec3(0.3f, 1.0f, 0.4f));
	}

	if (isInfectedGameOver) {
		font.RenderText(shader, U"당신은 감염되었습니다! Game over", width / 2.0f - 280.0f, height - 100.0f, 0.6f, glm::vec3(1.0f, 0.0f, 0.0f));
	}

	// 시작 화면 렌더링
	if (StartScreen) {
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

		// 어두운 배경 오버레이
		glBindTexture(GL_TEXTURE_2D, whiteTex);
		GLfloat bgVerts[] = {
			0.0f,          (float)height, 0.0f,  0.0f, 0.0f, 1.0f,  0.0f, 0.0f,
			0.0f,          0.0f,          0.0f,  0.0f, 0.0f, 1.0f,  0.0f, 1.0f,
			(float)width,  0.0f,          0.0f,  0.0f, 0.0f, 1.0f,  1.0f, 1.0f,
			(float)width,  (float)height, 0.0f,  0.0f, 0.0f, 1.0f,  1.0f, 0.0f,
		};
		GLuint bgIdx[] = { 0, 1, 2, 0, 2, 3 };
		glBufferData(GL_ARRAY_BUFFER, sizeof(bgVerts), bgVerts, GL_STATIC_DRAW);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(bgIdx), bgIdx, GL_STATIC_DRAW);
		glUniform3fv(glGetUniformLocation(shader.GetShaderID(), "outColor"), 1, glm::value_ptr(glm::vec3(0.08f, 0.04f, 0.04f)));
		glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

		titleText.BindTexture();
		drawUI(shader, height/2.f, height/2.f, width / 2.f, height / 2.f);

		// 상단 중앙 게임 제목 ("Agent Rescue Project")
		std::string titleStr = "Agent Rescue Project";
		float titleScale = 0.85f;
		float approxTitleW = titleStr.size() * 19.0f * titleScale;
		float titleX = (width - approxTitleW) * 0.5f -100.f;
		float titleY = height - 130.0f;

		titleFont.RenderText(shader, ascii_to_u32(titleStr), titleX + 3.0f, titleY - 3.0f, titleScale, glm::vec3(0.15f, 0.0f, 0.0f));
		titleFont.RenderText(shader, ascii_to_u32(titleStr), titleX, titleY, titleScale, glm::vec3(0.88f, 0.14f, 0.10f));

		// 중앙 PLAY 버튼 영역 
		float btnCx = width * 0.5f;
		float btnCy = height * 0.42f;
		float btnHalfW = 130.0f;
		float btnHalfH = 42.0f;

		glBindTexture(GL_TEXTURE_2D, whiteTex);
		drawUI(shader, btnHalfW + 4.0f, btnHalfH + 4.0f, btnCx, btnCy); // 테두리
		glUniform3fv(glGetUniformLocation(shader.GetShaderID(), "outColor"), 1, glm::value_ptr(glm::vec3(0.55f, 0.08f, 0.08f)));
		GLfloat btnVerts[] = {
			btnCx - btnHalfW, btnCy + btnHalfH, 0.0f,  0.0f, 0.0f, 1.0f,  0.0f, 0.0f,
			btnCx - btnHalfW, btnCy - btnHalfH, 0.0f,  0.0f, 0.0f, 1.0f,  0.0f, 1.0f,
			btnCx + btnHalfW, btnCy - btnHalfH, 0.0f,  0.0f, 0.0f, 1.0f,  1.0f, 1.0f,
			btnCx + btnHalfW, btnCy + btnHalfH, 0.0f,  0.0f, 0.0f, 1.0f,  1.0f, 0.0f,
		};
		glBufferData(GL_ARRAY_BUFFER, sizeof(btnVerts), btnVerts, GL_STATIC_DRAW);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(bgIdx), bgIdx, GL_STATIC_DRAW);
		glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

		font.RenderText(shader, ascii_to_u32("PLAY"), btnCx - 48.0f, btnCy - 16.0f, 0.65f, glm::vec3(1.0f, 0.95f, 0.90f));

		glDisable(GL_BLEND);
		glEnable(GL_DEPTH_TEST);
		glfwSwapBuffers(window);
		return;
	}

	glEnable(GL_DEPTH_TEST);
	glfwSwapBuffers(window);
}

void OpenGL::update() {
	// ak47를 화면에 고정시키기
	ak47.SetPos(getAk47pos(pCamera->eye));

	playerbody.SetPos(glm::vec3(pCamera->eye.x, pCamera->eye.y - 2.0f, pCamera->eye.z));
	playerbody.SetYaw(pCamera->yaw);
}

void OpenGL::Timer(double time)
{
	static GLdouble fir = glfwGetTime(), sec;

	sec = glfwGetTime();
	if (sec - fir >= time) {
		fir = sec;

		if (StartScreen) {
			return;
		}

		// 감염으로 게임 오버 후 5초 후 시작 화면으로 복귀
		if (isInfectedGameOver) {
			double elapsed = sec - infectedGameOverTime;

			// 1.5초 동안 정면(0도)에서 위쪽(-89도)으로 부드럽게 회전
			float progress = static_cast<float>(elapsed / 1.5);
			if (progress > 1.0f) progress = 1.0f;

			// 90도 회전 시 시선 벡터와 Up 벡터가 겹치는(짐벌 락) 현상 방지를 위해 -89도 사용
			pCamera->pitch = glm::radians(-89.0f) * progress;
			ak47.SetPitch(pCamera->pitch);

			if (elapsed >= 5.0) {
				returnToStartScreen();
			}
			return;
		}
		// 작업 처리	

		auto front = pCamera->getFront();
		glm::vec3 moveDelta = frontState * glm::vec3(front.x, 0.0f, front.z);
		front = glm::rotate(glm::mat4(1.0f), glm::radians(90.f), glm::vec3(0.0f, 1.0f, 0.0f)) * glm::vec4(front, 1.0f);
		moveDelta += leftState * glm::vec3(front.x, 0.0f, front.z);

		// 부상 정도에 따른 이동속도 감소 
		float speedMult = 1.0f;
		if (playerInjury == InjuryState::Minor) speedMult = 0.75f;
		else if (playerInjury == InjuryState::Critical) speedMult = 0.50f;
		moveDelta *= speedMult;

		for (auto& supply : supplies) {
			supply.update();
		}
		
		for (int i = 0; i < supplies.size(); ++i) {
			if (CollidModelCheck(pCamera->eye, supplies[i])) {
				isColliSupply = true;
				supplyIdx = i;
				break;
			}
			else if(isColliSupply) {
				isColliSupply = false;
				supplyIdx = -1;
			}
		}

		constexpr float bomberExplosionRange = 10.0f; // 폭파 사거리 (대미지 반경)
		constexpr float bomberTriggerRange = 6.0f;    // 점화 사거리 

		bool anyZombieNearby = false;

		for (int i = 0; i < zombies.size(); ) {
			auto& zombie = zombies[i];

				// 사망 애니메이션 재생 및 완료 시 제거
				if (zombie.isDying()) {
					zombie.update(zombie.getPos(), 1.0f / 60.0f);
						if (zombie.isDeathFinished()) {
							zombies.erase(zombies.begin() + i);
							continue;
						}
						++i;
						continue;
				}

			// 플레이어와의 수평 거리 계산
			glm::vec3 toPlayer = pCamera->eye - zombie.getPos();
			toPlayer.y = 0.0f;
			float distToPlayer = glm::length(toPlayer);

			if (zombie.getKind() == Zombie::ZomKind::Bomber && !zombie.getIsPrimed()) {
				if (distToPlayer <= bomberTriggerRange) {
					SoundSys::playEffect("sound\\damage-taken.mp3", "dmg_taken");
					zombie.startFuse();
					std::cout << "폭파 좀비 점화! 0.7초 뒤 폭발!\n";
				}
			}

			// 인식 범위 안-> 플레이어, 밖-> 캠프 외벽 목표로 설정
			bool targetingPlayer = (distToPlayer <= zombieDetectRange);
			glm::vec3 targetPos = pCamera->eye;

			if (!targetingPlayer && !camps.empty()) {
				targetPos = getClosestCampPoint(zombie.getPos(), camps[0]);
			}

			bool isAttackingCamp = (!targetingPlayer && zombie.isAttacking()); 
			glm::vec3 campAttackAnchorPos = zombie.getPos();

			glm::vec3 prevZombiePos = zombie.getPos(); 
			zombie.update(targetPos, 1.0f / 60.0f);

			if (isAttackingCamp) { 
				glm::vec3 anchorDelta = campAttackAnchorPos - zombie.getPos(); 
				zombie.addPos(anchorDelta); 
				zombie.update(targetPos, 0.0f); 
			} 
			else {

				glm::vec3 movedPos = zombie.getPos();
				float deltaX = movedPos.x - prevZombiePos.x;
				float deltaZ = movedPos.z - prevZombiePos.z;
				zombie.addPos(glm::vec3(-deltaX, 0.0f, -deltaZ));

				bool movedX = false;
				bool movedZ = false;

				glm::vec3 curChk(zombie.getPos().x, 4.0f, zombie.getPos().z);
				bool curColliding = checkCollision(curChk);

				// 이미 충돌 상태(끼임)면 바깥으로 밀어내기
				if (curColliding) {
					const float pushStep = 0.2f;
					glm::vec3 pushDirs[4] = {
						glm::vec3( pushStep, 0.0f, 0.0f),
						glm::vec3(-pushStep, 0.0f, 0.0f),
						glm::vec3(0.0f, 0.0f,  pushStep),
						glm::vec3(0.0f, 0.0f, -pushStep)
					};
					for (auto& pd : pushDirs) {
						glm::vec3 cand(zombie.getPos().x + pd.x, 4.0f, zombie.getPos().z + pd.z);
						if (!checkCollision(cand) && cand.z >= Mincampbackz) {
							zombie.addPos(pd);
							curColliding = false;
							break;
						}
					}
				}

				if (!curColliding) {
					glm::vec3 nextZombieX(zombie.getPos().x + deltaX, 4.0f, zombie.getPos().z);
					if (std::abs(deltaX) > 0.0001f && !checkCollision(nextZombieX)) {
						zombie.addPos(glm::vec3(deltaX, 0.0f, 0.0f));
						movedX = true;
					}

					glm::vec3 nextZombieZ(zombie.getPos().x, 4.0f, zombie.getPos().z + deltaZ);
					if (std::abs(deltaZ) > 0.0001f && !checkCollision(nextZombieZ) && nextZombieZ.z >= Mincampbackz) {
						zombie.addPos(glm::vec3(0.0f, 0.0f, deltaZ));
						movedZ = true;
					}
				}

				// 벽에 막혀 거의 못 움직일 때 좌/우 우회 시도
				if (!movedX && !movedZ && (std::abs(deltaX) > 0.0001f || std::abs(deltaZ) > 0.0001f)) {
					glm::vec3 desired(deltaX, 0.0f, deltaZ);
					float step = glm::length(desired);
					if (step > 0.0001f) {
						glm::vec3 dir = desired / step;
						glm::vec3 right(dir.z, 0.0f, -dir.x);
						glm::vec3 tryDirs[4] = {
							glm::normalize(dir * 0.2f + right * 0.8f),
							glm::normalize(dir * 0.2f - right * 0.8f),
							right,
							-right
						};

						// 목표에 더 가까워지는 쪽 우선, 단 좀비별로 좌/우 시작을 섞어 몰림 방지
						int order[4] = { 0, 1, 2, 3 };
						auto distFor = [&](int idxDir) {
							glm::vec3 cand = zombie.getPos() + tryDirs[idxDir] * step;
							return glm::length(glm::vec3(targetPos.x - cand.x, 0.0f, targetPos.z - cand.z));
						};
						if (distFor(1) < distFor(0)) std::swap(order[0], order[1]);
						if (distFor(3) < distFor(2)) std::swap(order[2], order[3]);
						int flip = (static_cast<int>(std::floor(zombie.getPos().x * 2.0f + zombie.getPos().z * 3.0f)) & 1);
						if (flip) {
							std::swap(order[0], order[1]);
							std::swap(order[2], order[3]);
						}

						for (int oi = 0; oi < 4; ++oi) {
							const glm::vec3& td = tryDirs[order[oi]];
							glm::vec3 candPos = zombie.getPos() + td * step;
							bool canX = !checkCollision(glm::vec3(candPos.x, 4.0f, zombie.getPos().z));
							bool canZ = !checkCollision(glm::vec3(zombie.getPos().x, 4.0f, candPos.z))
								&& (candPos.z >= Mincampbackz);
							if (canX || canZ) {
								if (canX) zombie.addPos(glm::vec3(td.x * step, 0.0f, 0.0f));
								if (canZ) zombie.addPos(glm::vec3(0.0f, 0.0f, td.z * step));
								break;
							}
						}
					}
				}

				zombie.update(targetPos, 0.0f);
			}
			// 0.7초 경과 후 폭발 처리
			if (zombie.hasExploded()) {
				// 폭발 애니메이션 생성
				explosionEffects.emplace_back(zombie.getPos() + glm::vec3(0.0f, 2.0f, 0.0f));

				// 폭발 시 플레이어가 폭파 사거리 안에 있으면 대미지 + 부상 적용
				if (distToPlayer <= bomberExplosionRange) {
					playerInfection += 30;
					if (playerInfection > maxInfection) playerInfection = maxInfection;

					applyZombieInjury(Zombie::ZomKind::Bomber);
					std::cout << "폭발 피격! 현재 감염도: : " << playerInfection << " / 상태: " << getInjuryText() << '\n';

					if (playerInfection >= maxInfection) {
						std::cout << "당신은 감염되었습니다! Game over\n";
						isInfectedGameOver = true;
						infectedGameOverTime = sec;
						SoundSys::stopAlias("game_bgm"); 
						SoundSys::playEffect("sound\\defeat_sound.mp3", "defeat");
					}
				}

				// 폭발한 좀비 제거
				zombies.erase(zombies.begin() + i);
				continue;
			}

			if (zombie.getIsPrimed()) {
				++i;
				continue;
			}

			// 목표에 따른 공격 판정
			if (targetingPlayer) {
				anyZombieNearby = true;
				for (const auto& part : zombie.getParts()) {
					if (CollidModelCheck(part.getPos(), playerbody, 0.5f)) {
						if (sec - lasthittime >= hitcooltime) {
							SoundSys::playEffect("sound\\zombie-attack.mp3", "zom_atk");
							int infectionAdd = 10;
	
							if (zombie.getKind() == Zombie::ZomKind::Dog) infectionAdd = 15;
							else if (zombie.getKind() == Zombie::ZomKind::Bomber) infectionAdd = 30;

							playerInfection += infectionAdd;
							if (playerInfection > maxInfection) playerInfection = maxInfection;

							applyZombieInjury(zombie.getKind());

							lasthittime = sec;
							std::cout << "피격! 남은 체력: " << playerInfection << " / 상태: " << getInjuryText() << '\n';

							if (playerInfection >= maxInfection) {
								std::cout << "당신은 감염되었습니다! Game over\n";
								isInfectedGameOver = true;
								infectedGameOverTime = sec;
								SoundSys::stopAlias("game_bgm"); 
								SoundSys::playEffect("sound\\defeat_sound.mp3", "defeat");
							}
						}
						break;
					}
				}
			}
			else if (zombie.isAttacking()) {
				if (sec - lastBaseHitTime >= hitcooltime) {
					SoundSys::playEffect("sound\\zombie-attack.mp3", "zom_atk");
					SoundSys::playEffect("sound\\damage-taken.mp3", "dmg_taken");
					int damage = 10;
					if (zombie.getKind() == Zombie::ZomKind::Dog) damage = 15;
					else if (zombie.getKind() == Zombie::ZomKind::Bomber) damage = 30;

					baseHP -= damage;
					if (baseHP < 0) baseHP = 0;

					lastBaseHitTime = sec;
					std::cout << "기지 피격! 남은 기지 내구도: " << baseHP << '\n';

					if (baseHP == 0) {
						std::cout << "Base Destroyed! Game Over\n";
						SoundSys::stopAlias("game_bgm"); 
						SoundSys::playEffect("sound\\defeat_sound.mp3", "defeat");
						returnToStartScreen();
					}
				}
			}
			++i;
		}

		std::vector<glm::vec3> preSepPos; // 밀어내기 전 좀비 위치 저장
		preSepPos.reserve(zombies.size());
		for (const auto& z : zombies) {
			preSepPos.push_back(z.getPos());
		}

		separateZombies();

		for (size_t idx = 0; idx < zombies.size(); ++idx) {
			if (zombies[idx].isDying()) continue;

			glm::vec3 toPlr = pCamera->eye - zombies[idx].getPos(); 
			toPlr.y = 0.0f;
			bool attackingCampNow = (glm::length(toPlr) > zombieDetectRange) && zombies[idx].isAttacking();

			glm::vec3 beforePos = preSepPos[idx];
			glm::vec3 afterPos = zombies[idx].getPos();
			float sepX = attackingCampNow ? 0.0f : (afterPos.x - beforePos.x); 
			float sepZ = attackingCampNow ? 0.0f : (afterPos.z - beforePos.z);
			zombies[idx].addPos(glm::vec3(-(afterPos.x - beforePos.x), 0.0f, -(afterPos.z - beforePos.z)));

			if (!checkCollision(glm::vec3(zombies[idx].getPos().x + sepX, 4.0f, zombies[idx].getPos().z))) {
				zombies[idx].addPos(glm::vec3(sepX, 0.0f, 0.0f));
			}
			if (!checkCollision(glm::vec3(zombies[idx].getPos().x, 4.0f, zombies[idx].getPos().z + sepZ)) &&
				(zombies[idx].getPos().z + sepZ) >= Mincampbackz) {
				zombies[idx].addPos(glm::vec3(0.0f, 0.0f, sepZ));
			}

			glm::vec3 faceTarget = pCamera->eye;
			if (glm::length(toPlr) > zombieDetectRange && !camps.empty()) {
				faceTarget = getClosestCampPoint(zombies[idx].getPos(), camps[0]);
			}
			zombies[idx].update(faceTarget, 0.0f);
		}
		
		if (anyZombieNearby && (sec - lastZombieAmbientTime >= 4.0)) {
			lastZombieAmbientTime = sec;
			SoundSys::playEffect("sound\\zombie_sound.mp3", "zom_amb");
		}

		// 웨이브 클리어 및 다음 웨이브 진행
		if (zombies.empty()) {
			if (currentWave >= MAX_WAVE) {
				std::cout << "All Waves Clear! 요원 구출 성공!\n";
				SoundSys::stopAlias("game_bgm");
				SoundSys::playEffect("sound\\victory_sound.mp3", "victory");
				returnToStartScreen();
			}
			else if (!waitingNextWave) {
				waitingNextWave = true;
				waveClearTime = sec;
				std::cout << "Wave " << currentWave << " 클리어! 3초 후 다음 웨이브 시작...\n";

				if (currentWave == 1 || currentWave == 3 || currentWave == 5 || currentWave == 7) {
					supplies.emplace_back(glm::vec3(pCamera->eye.x, 40.0f, pCamera->eye.z), glm::vec3(0.0f, -0.1f, 0.0f));
					supplyDropNoticeTime = sec;
					supplyDropNoticeWave = currentWave;
				}
			}
			else if (sec - waveClearTime >= waveInterval) {
				waitingNextWave = false;
				currentWave++;
				spawnWave(currentWave);
			}
		}

		if (playerInjury != InjuryState::Normal) {
			if (sec - lastBleedTime >= 1.0) {
				lastBleedTime = sec;

				int infectionInc = 0;
				if (playerInjury == InjuryState::Minor) infectionInc = 1;
				else if (playerInjury == InjuryState::Severe) infectionInc = 3;
				else if (playerInjury == InjuryState::Critical) infectionInc = 5;

				playerInfection += infectionInc;
				if (playerInfection > maxInfection) playerInfection = maxInfection;

				std::cout << "부상 감염(+" << infectionInc << "%)! 현재 감염도: " << playerInfection << "%\n";

				if (playerInfection >= maxInfection) {
					std::cout << "당신은 감염되었습니다! Game over\n";
					isInfectedGameOver = true;
					infectedGameOverTime = sec;
					SoundSys::stopAlias("game_bgm"); 
					SoundSys::playEffect("sound\\defeat_sound.mp3", "defeat");
				}
			}
		}

		if (shooting and not reload and magazine > 0 and glm::vec3() == aniPos) {
			magazine -= 1;
			aniPos = glm::vec3(0.0f, 0.0f, -0.3f);
			SoundSys::playEffect("sound\\ak47_sound.mp3", "ak_fire");

			glm::vec3 muzzlePosition = getAk47pos(pCamera->eye, glm::vec3(0.0f, 0.255f, 2.5f));

			glm::vec3 fireDirection = glm::normalize(pCamera->getFront());

			bullets.emplace_back(muzzlePosition, fireDirection, isAimed);
			muzzleFlashes.emplace_back(muzzlePosition,fireDirection);
		}
		else {
			if (not reload and magazine == 0) {
				if (totalMagazine > 0) {
					reload = true;
					reloadFirstTime = glfwGetTime();
					SoundSys::playEffect("sound\\ak47_reload.mp3", "ak_reload");
				}
			} else {
				aniPos += glm::vec3(0.0f, 0.0f, 0.05f);
				if (aniPos.z >= 0.0f) aniPos = glm::vec3();
			}
		}

		glm::vec3 nextX = pCamera->eye + glm::vec3(moveDelta.x, 0.0f, 0.0f);
		if (not checkCollision(nextX)) {
			pCamera->eye.x = nextX.x;
		}

		glm::vec3 nextZ = pCamera->eye + glm::vec3(0.0f, 0.0f, moveDelta.z);
		if (not checkCollision(nextZ) && nextZ.z >= playerMinZ) {
			pCamera->eye.z = nextZ.z;
		}

		// 이펙트 위치 처리
		for (auto& effect : impactEffects) {
			effect.update(1.0f / 60.0f);
		}

		impactEffects.erase(
			std::remove_if(
				impactEffects.begin(),
				impactEffects.end(),
				[](const ImpactEffect& effect) {
					return effect.isDead();
				}
			),
			impactEffects.end()
		);

		glm::vec3 currentMuzzlePosition = getAk47pos(
			pCamera->eye,
			glm::vec3(0.0f, 0.255f, 2.5f)
		);

		glm::vec3 currentFireDirection =
			glm::normalize(pCamera->getFront());

		for (auto& muzzleFlash : muzzleFlashes) {
			muzzleFlash.update(
				1.0f / 60.0f,
				currentMuzzlePosition,
				currentFireDirection
			);
		}

		muzzleFlashes.erase(
			std::remove_if(
				muzzleFlashes.begin(),
				muzzleFlashes.end(),
				[](const MuzzleFlash& muzzleFlash) {
					return muzzleFlash.isDead();
				}
			),
			muzzleFlashes.end()
		);

		for (auto& exp : explosionEffects) {
			exp.update(1.0f / 60.0f);
		}
		explosionEffects.erase(
			std::remove_if(
				explosionEffects.begin(),
				explosionEffects.end(),
				[](const ExplosionEffect& exp) { return exp.isDead(); }
			),
			explosionEffects.end()
		);

		if (isJump) {
			pCamera->eye += glm::vec3(0.0f, glm::cos(delta), 0.0f);
			delta += glm::radians(5.0f);

			if (delta >= glm::radians(180.0f)) {
				pCamera->eye = glm::vec3(pCamera->eye.x, 4.0f, pCamera->eye.z);
				isJump = false;
			}
		}
		if (bullets.size() > 0) {
			for (int i = 0; i < bullets.size(); ++i) {
				glm::vec3 previousPosition = bullets[i].getPos();

				bullets[i].update();

				glm::vec3 currentPosition = bullets[i].getPos();

				bool hitZombie = false;
				bool hitBuilding = false;

				// 좀비 충돌 검사
				for (int z = 0; z < zombies.size(); ++z) {
					if (zombies[z].isDying()) continue;

					for (const auto& part : zombies[z].getParts()) {
						CollisionHit hit = SegmentModelCheck(
							previousPosition,
							currentPosition,
							part
						);

						if (hit.hit) {
							// 표면에서 약간 바깥쪽에 이펙트 표시
							glm::vec3 effectPosition =
								hit.position + hit.normal * 0.03f;

							impactEffects.emplace_back(
								effectPosition,
								hit.normal,
								true
							);

							zombies[z].takeDamage(20);

							hitZombie = true;
							break;
						}
					}

					if (hitZombie)
						break;
				}

				if (hitZombie) {
					bullets.erase(bullets.begin() + i--);
					continue;
				}

				// 건물 충돌 검사
				for (const auto& building : buildings) {
					CollisionHit hit = SegmentModelCheck(
						previousPosition,
						currentPosition,
						building
					);

					if (hit.hit) {
						glm::vec3 effectPosition =
							hit.position + hit.normal * 0.03f;

						impactEffects.emplace_back(
							effectPosition,
							hit.normal,
							false
						);

						hitBuilding = true;
						break;
					}
				}

				// 캠프도 건물과 동일하게 처리
				if (!hitBuilding) {
					for (const auto& camp : camps) {
						CollisionHit hit = SegmentModelCheck(
							previousPosition,
							currentPosition,
							camp
						);

						if (hit.hit) {
							glm::vec3 effectPosition =
								hit.position + hit.normal * 0.03f;

							impactEffects.emplace_back(
								effectPosition,
								hit.normal,
								false
							);

							hitBuilding = true;
							break;
						}
					}
				}

				if (hitBuilding) {
					bullets.erase(bullets.begin() + i--);
					continue;
				}

				// 맵 밖으로 나간 총알 제거
				if (std::abs(currentPosition.x) >= 1024.0f ||
					std::abs(currentPosition.y) >= 100.0f ||
					std::abs(currentPosition.z) >= 1024.0f) {
					bullets.erase(bullets.begin() + i--);
					continue;
				}
			}
		}
		if (reload) {
			float currentReloadTime = (playerInjury == InjuryState::Critical) ? reloadTime * 1.5f : reloadTime;
			if (sec - reloadFirstTime >= currentReloadTime) {
				reload = false;
				int diff = 30 - magazine;
				if (totalMagazine >= diff) {
					totalMagazine -= diff;
					magazine += diff;
				}
				else {
					magazine += totalMagazine;
					totalMagazine = 0;
			
				}
			}
		}

		

		// std::cout << "(" << pCamera->eye.x << ", " << pCamera->eye.y << ", " << pCamera->eye.z << ")\n";
	}
}

// 콜백 함수
void OpenGL::keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	switch (key) {
	case GLFW_KEY_Q:
	case GLFW_KEY_ESCAPE:
		if (action == GLFW_RELEASE) return;
		if (glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED) {
			glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
			MouseEntered = false;
		}
		else if (StartScreen) {
			glfwSetWindowShouldClose(window, true);
		}
		else { returnToStartScreen(); }
		break;
	case GLFW_KEY_ENTER:
		if (action == GLFW_PRESS && !StartScreen && !isInfectedGameOver) {
			// 디버그: 현재 웨이브 적 전부 제거 후 다음 웨이브로 진행
			zombies.clear();
			impactEffects.clear();
			muzzleFlashes.clear();
			explosionEffects.clear();

			if (currentWave >= MAX_WAVE) {
				std::cout << "All Waves Clear! 요원 구출 성공!\n";
				SoundSys::stopAlias("game_bgm");
				SoundSys::playEffect("sound\\victory_sound.mp3", "victory");
				returnToStartScreen();
			}
			else {
				waitingNextWave = false;
				currentWave++;
				spawnWave(currentWave);
			}
		}
		break;
	case GLFW_KEY_R:
		if (not reload and magazine < 30 and totalMagazine > 0)
		{
			reload = true;
			isAimed = false;
			reloadFirstTime = glfwGetTime();
			SoundSys::playEffect("sound\\ak47_reload.mp3", "ak_reload");
		}
		break;
	case GLFW_KEY_W:
		if (action == GLFW_PRESS)
			frontState += pixelpersec;
		if (action == GLFW_RELEASE)
			frontState -= pixelpersec;
			
		break;
	case GLFW_KEY_A:
		if (action == GLFW_PRESS)
			leftState += pixelpersec;
		if (action == GLFW_RELEASE)
			leftState -= pixelpersec;
		break;
	case GLFW_KEY_S:
		if (action == GLFW_PRESS)
			frontState -= pixelpersec;
		if (action == GLFW_RELEASE)
			frontState += pixelpersec;
		break;
	case GLFW_KEY_D:
		if (action == GLFW_PRESS)
			leftState -= pixelpersec;
		if (action == GLFW_RELEASE)
			leftState += pixelpersec;
		break;
	case GLFW_KEY_F:
		if (isColliSupply) {
			SoundSys::playEffect("sound\\supply_open_sound.mp3", "supply_open");
			auto knd = supplies[supplyIdx].getKind();
			//
			switch (knd) {
			case Supply::Kind::None:
				// 기본
				std::cout << "기본" << '\n';
				break;
			case Supply::Kind::CampHealth:
				campRepairCount += 1;
				// 감염 치료 키트 획득
				std::cout << "감염 치료 키트 획득! 보유량: " << campRepairCount << '\n';
				break;
			case Supply::Kind::InjuryTreatment:
				injuryTreatCount+= 3;
				// 부상 치료
				std::cout << "부상 치료 템 획득! 보유량: " << injuryTreatCount << '\n';
				break;
			}
			totalMagazine += 90;

			supplies.erase(supplies.begin() + supplyIdx);
			isColliSupply = false;
			supplyIdx = -1;
		}
		break;
		case GLFW_KEY_1:
			if (action == GLFW_PRESS) {
				if (campRepairCount > 0) {
					campRepairCount--;
					playerInfection = std::max(0, playerInfection - 30);
					SoundSys::playEffect("sound\\recovery_sound.mp3", "heal_item");
					std::cout << "감염도 회복! 현재 감염도: " << playerInfection << "% / 남은 치료 키트: " << campRepairCount << '\n';
				}
			}
			break;
		case GLFW_KEY_2:
			if (action == GLFW_PRESS) {
				if (injuryTreatCount > 0 && playerInjury != InjuryState::Normal) {
					injuryTreatCount--;
					playerInjury = InjuryState::Normal;
					SoundSys::playEffect("sound\\bandage_sound.mp3", "bandage_item");
					std::cout << "부상 치료 완료! 남은 치료 템: " << injuryTreatCount << '\n';
				}
			}
			break;
	case GLFW_KEY_F1:
		pCamera->move(glm::vec3(1.f, 0.0f, 0.0f));
		break;
	case GLFW_KEY_F2:
		pCamera->move(glm::vec3(-1.f, 0.0f, 0.0f));
		break;
	case GLFW_KEY_F3:
		pCamera->move(glm::vec3(0.0f, -1.f, 0.0f));
		break;
	case GLFW_KEY_F4:
		pCamera->move(glm::vec3(0.0f, 1.f, 0.0f));
		break;
	case GLFW_KEY_F5:
		pCamera->move(glm::vec3(0.0f, 0.0f, -1.f));
		break;
	case GLFW_KEY_F6:
		pCamera->move(glm::vec3(0.0f, 0.0f, 1.f));
		break;
	case GLFW_KEY_F7:
		pCamera->RotateYaw(glm::radians(-1.0f));
		break;
	case GLFW_KEY_F8:
		pCamera->RotateYaw(glm::radians(1.0f));
		break;
	}

}
void OpenGL::MouseButtonCallback(GLFWwindow* window, int button, int action, int mods) 
{
	if (StartScreen) {
		if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
			double cxPos, cyPos;
			glfwGetCursorPos(window, &cxPos, &cyPos);

			// GLFW 커서 좌표는 위쪽이 0이므로 OpenGL 2D 좌표(아래쪽이 0)로 변환
			float glY = static_cast<float>(height) - static_cast<float>(cyPos);
			float glX = static_cast<float>(cxPos);

			float btnCx = width * 0.5f;
			float btnCy = height * 0.42f;
			float btnHalfW = 130.0f;
			float btnHalfH = 42.0f;

			if (glX >= btnCx - btnHalfW && glX <= btnCx + btnHalfW &&
				glY >= btnCy - btnHalfH && glY <= btnCy + btnHalfH) {
				StartScreen = false;
				resetGameState();
				glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
				glfwGetCursorPos(window, &lastX, &lastY);
				MouseEntered = true;
				SoundSys::playBGM("sound\\game_bgm.mp3", "game_bgm");
			}
		}
		return;
	}

	switch (button) {
	case GLFW_MOUSE_BUTTON_LEFT:
		if (action == GLFW_PRESS) {
			if (MouseEntered) {
				shooting = true;
			}

			if (glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_NORMAL) {
				glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
				glfwGetCursorPos(window, &lastX, &lastY);
				MouseEntered = true;
			}

		}
		else {
			shooting = false;
		}
		break;

	case GLFW_MOUSE_BUTTON_RIGHT:
		if (action == GLFW_PRESS) {
			// 중상 상태이거나 재장전 중일 때 정조준 불가
			if (playerInjury != InjuryState::Severe && !reload) {
				isAimed = true;
			}
			else {
				isAimed = false;
			}
		}
		else {
			isAimed = false;
		}
		break;
	}
}
void OpenGL::CursorPosCallback(GLFWwindow* window, double xpos, double ypos) 
{


	if (MouseEntered && !isInfectedGameOver) {
		auto dirX = xpos - lastX;
		auto dirY = ypos - lastY;


		float sensitivity = 0.003f;
		pCamera->yaw += sensitivity  * -dirX;
		pCamera->pitch += sensitivity * dirY;

		if (pCamera->pitch > glm::radians(89.0f)) pCamera->pitch = glm::radians(89.0f);
		if (pCamera->pitch < glm::radians(-89.0f)) pCamera->pitch = glm::radians(-89.0f);

		ak47.SetPitch(pCamera->pitch);
		ak47.SetYaw(pCamera->yaw);
		lastX = xpos, lastY = ypos;
	}
}
void OpenGL::CursorEnterCallback(GLFWwindow* window, int entered)
{
	
}
void OpenGL::ScrollCallback(GLFWwindow* window, double xoffset, double yoffset) {}

void OpenGL::CharCallback(GLFWwindow* window, unsigned int codepoint)
{
	switch (codepoint) {

	case ' ':
		if (not isJump) {
			isJump = true;
			delta = 0.0f;
		}
		break;
	}
}
void OpenGL::FramebufferSizeCallback(GLFWwindow* window, int width, int height) {}
void OpenGL::windowSizeCallback(GLFWwindow* window, int width, int height) { SetViewport(0, 0, width, height); }




