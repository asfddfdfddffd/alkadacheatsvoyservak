#include "CPed.h"
#include <algorithm>
#include <cctype>
#include "../../../ImGui/imgui.h"
#include "../../../ImGui/imgui_internal.h"

bool CPed::get_player(uintptr_t& base)
{
	ptr = base;
	return ptr == NULL ? false : true;
}

uintptr_t CPed::get_weaponmanager()
{
	return m.Read<uintptr_t>(ptr + offset::m_pWeaponManager);
}

uintptr_t CPed::get_weaponinfo()
{
	return m.Read<uintptr_t>(weaponmanager + 0x20);
}
uint32_t CPed::get_weaponhash()
{
	return m.Read<uint32_t>(weaponinfo + 0x10);
}

bool CPed::isPlayer()
{
	return player_info != NULL;
}

bool CPed::isDead()
{
	return m_fHealth <= 0 || m_pVecPosition == Vector3(0.f, 0.f, 0.f);
}

bool CPed::Update()
{
	boneCache.clear();
	player_info = m.Read<uintptr_t>(ptr + offset::m_pInfo);
	weaponmanager = get_weaponmanager();
	weaponinfo = get_weaponinfo();

	m_fHealth = m.Read<float>(ptr + offset::m_pHealth);
	m_pVecPosition = m.Read<Vector3>(ptr + offset::m_pLocation);

	if (isDead())
		return false;

	m_fArmor = m.Read<float>(ptr + offset::m_pArmor);
	m_fMaxHealth = m.Read<float>(ptr + offset::m_pMaxHealth);
	m_pBoneMatrix = m.Read<Matrix>(ptr + offset::m_bMatrix);
	UpdateBones();

	return true;
}

void CPed::UpdateBones()
{
	CBone bone = m.Read<CBone>(ptr + offset::m_pBoneList);
	BoneList[HEAD] = Vec3_Transform(&bone.gHead, &m_pBoneMatrix);
	BoneList[LEFTFOOT] = Vec3_Transform(&bone.gLeftFoot, &m_pBoneMatrix);
	BoneList[RIGHTFOOT] = Vec3_Transform(&bone.gRightFoot, &m_pBoneMatrix);
	BoneList[LEFTANKLE] = Vec3_Transform(&bone.gLeftAnkle, &m_pBoneMatrix);
	BoneList[RIGHTANKLE] = Vec3_Transform(&bone.gRightAnkle, &m_pBoneMatrix);
	BoneList[LEFTHAND] = Vec3_Transform(&bone.gLeftHand, &m_pBoneMatrix);
	BoneList[RIGHTHAND] = Vec3_Transform(&bone.gRightHand, &m_pBoneMatrix);
	BoneList[NECK] = Vec3_Transform(&bone.gNeck, &m_pBoneMatrix);
	BoneList[HIP] = Vec3_Transform(&bone.gHip, &m_pBoneMatrix);
}

bool CPed::IsGameInvisible()
{
	if (!ptr) return false;
	uint32_t flag1 = m.Read<uint32_t>(ptr + 0x1474);
	if ((flag1 & (1 << 26)) != 0) return true;
	uint32_t flag2 = m.Read<uint32_t>(ptr + 0x1494);
	if ((flag2 & (1 << 26)) != 0) return true;
	return false;
}

bool CPed::IsVisible()
{
	if (m.Read<BYTE>(ptr + offset::m_VisibleCheck) == 8) {
		return true;
	}
	return false;
}
void CalculateBones(__m128* a1, Vector4 a2, Vector4 a3, Vector4 a4, Vector4 a5, Vector4 a6, Vector4 a7, Vector4 a8, Vector4 a9)
{
	__m128 a2_128 = _mm_set_ps(a2.w, a2.z, a2.y, a2.x);
	__m128 a3_128 = _mm_set_ps(a3.w, a3.z, a3.y, a3.x);
	__m128 a4_128 = _mm_set_ps(a4.w, a4.z, a4.y, a4.x);
	__m128 a5_128 = _mm_set_ps(a5.w, a5.z, a5.y, a5.x);
	__m128 a6_128 = _mm_set_ps(a6.w, a6.z, a6.y, a6.x);
	__m128 a7_128 = _mm_set_ps(a7.w, a7.z, a7.y, a7.x);
	__m128 a8_128 = _mm_set_ps(a8.w, a8.z, a8.y, a8.x);
	__m128 a9_128 = _mm_set_ps(a9.w, a9.z, a9.y, a9.x);

	__m128i a2i = _mm_castps_si128(a2_128);
	__m128i a3i = _mm_castps_si128(a3_128);
	__m128i a4i = _mm_castps_si128(a4_128);
	__m128i a5i = _mm_castps_si128(a5_128);
	__m128i a6i = _mm_castps_si128(a6_128);
	__m128i a7i = _mm_castps_si128(a7_128);
	__m128i a8i = _mm_castps_si128(a8_128);
	__m128i a9i = _mm_castps_si128(a9_128);

	__m128i v12 = _mm_shuffle_epi32(a8i, 0);
	__m128i v13 = _mm_shuffle_epi32(a8i, 0x55);
	__m128i v14 = _mm_shuffle_epi32(a8i, 0xAA);
	__m128i v16 = _mm_shuffle_epi32(a9i, 0);
	__m128i v17 = _mm_shuffle_epi32(a9i, 0x55);
	__m128i v18 = _mm_shuffle_epi32(a9i, 0xAA);
	__m128 v19 = _mm_mul_ps(a4_128, _mm_castsi128_ps(_mm_shuffle_epi32(a7i, 0xAA)));
	__m128 v20 = _mm_add_ps(
		_mm_mul_ps(a3_128, _mm_castsi128_ps(_mm_shuffle_epi32(a7i, 0x55))),
		_mm_mul_ps(a2_128, _mm_castsi128_ps(_mm_shuffle_epi32(a7i, 0))));
	__m128 v21 = a2_128;

	*a1 = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(v21, _mm_castsi128_ps(v16)), a5_128), _mm_mul_ps(a3_128, _mm_castsi128_ps(v17))), _mm_mul_ps(a4_128, _mm_castsi128_ps(v18)));
}

void GetPedBonePosition(uintptr_t a1, unsigned int wMask, __m128* a3)
{
	Matrix v4 = m.Read<Matrix>(m.Read<uintptr_t>(a1 + 0x8));
	Matrix result = m.Read< Matrix >(m.Read<uintptr_t>(a1 + 0x18) + (wMask << 6));

	__m128 vOut;
	CalculateBones(&vOut, Vector4(v4._11, v4._12, v4._13, v4._14),
		Vector4(v4._21, v4._22, v4._23, v4._24),
		Vector4(v4._31, v4._32, v4._33, v4._34),
		Vector4(v4._41, v4._42, v4._43, v4._44),
		Vector4(result._11, result._12, result._13, result._14),
		Vector4(result._21, result._22, result._23, result._24),
		Vector4(result._31, result._32, result._33, result._34),
		Vector4(result._41, result._42, result._43, result._44));

	*a3 = vOut;
}

uintptr_t GetPedBoneIndex(uint64_t crSkeletonData2, uint16_t wMask)
{
	uint64_t crSkeletonData = m.Read<uint64_t>(crSkeletonData2);

	if (crSkeletonData < 0xCCCCCCCCCCCC)
	{
		if (m.Read<int16_t>(crSkeletonData + 0x1A))
		{
			uint16_t v1 = m.Read<uint16_t>(crSkeletonData + 0x18);
			if (v1)
			{
				int64_t v2 = m.Read<int64_t>(crSkeletonData + 0x10);

				int adawfa = 0;
				for (int64_t i = m.Read<int64_t>(v2 + 0x8 * (wMask % v1)); ; i = m.Read<int64_t>(i + 0x8))
				{
					adawfa++;

					if (adawfa > 3)
						return false;

					if (!i || i >= 0xCCCCCCCCCCCCCC)
						return false;

					int v5 = m.Read<int>(i);
					if (wMask == v5)
					{
						return m.Read<int>(i + 0x4);
					}
				}
			}
		}
		else if (wMask < m.Read<uint64_t>(crSkeletonData + 0x5E))
		{
			return wMask;
		}
	}

	return -1;
}
Vector3 FromM128(__m128 in) {
	return Vector3(in.m128_f32[0], in.m128_f32[1], in.m128_f32[2]);
}

Vector3 get_bonePosition(uintptr_t ped, uint16_t mask)
{
	if (!ped || ped < 0x10000 || ped > 0x7FFFFFFFFFFF) return Vector3(0.f, 0.f, 0.f);
	__m128 result = m.Read<__m128>(ped + 0x90);

	uint64_t FragInstNMGta = m.Read<uint64_t>(ped + offset::FragInst);
	if (FragInstNMGta && FragInstNMGta > 0x10000 && FragInstNMGta < 0x7FFFFFFFFFFF)
	{
		uint64_t fragMeta = m.Read<uint64_t>(FragInstNMGta + 0x68);
		if (fragMeta && fragMeta > 0x10000 && fragMeta < 0x7FFFFFFFFFFF)
		{
			uint64_t crSkeletonData = m.Read<uint64_t>(fragMeta + 0x178);

			if (crSkeletonData && crSkeletonData > 0x10000 && crSkeletonData < 0x7FFFFFFFFFFF)
			{
				uintptr_t bone_index = GetPedBoneIndex(crSkeletonData, mask);

				if (bone_index != (uintptr_t)-1)
					GetPedBonePosition(crSkeletonData, (unsigned int)bone_index, &result);
			}
		}
	}

	return FromM128(result);
};

Vector3 CPed::get_cached_bonePosition(uint16_t mask)
{
	auto it = boneCache.find(mask);
	if (it != boneCache.end()) return it->second;
	Vector3 pos = get_bonePosition(ptr, mask);
	boneCache[mask] = pos;
	return pos;
}

enum Bones {
	SKULL = 0x999F,
	HEAD1 = 0x796E,
	NECK1 = 0x9995,
	RIGHT_HAND = 0xDEAD,
	RIGHT_FOREARM = 0x6E5C,
	RIGHT_UPPER_ARM = 0x9D4D,
	RIGHT_CLAVICLE = 0x29D2,

	LEFT_HAND = 0x49D9,
	LEFT_FOREARM = 0xEEEB,
	LEFT_UPPER_ARM = 0xB1C5,
	LEFT_CLAVICLE = 0xFCD9,

	PELVIS = 0x2E28,
	SPINE_ROOT = 0xE0FD,
	SPINE0 = 0x60F2,
	SPINE1 = 0x60F0,
	SPINE2 = 0x60F1,
	SPINE3 = 0x60F2,

	RIGHT_TOE = 0x512D,
	RIGHT_FOOT = 0xCC4D,
	RIGHT_CALF = 0x9000,
	RIGHT_THIGH = 0xCA72,
	LEFT_TOE = 0x083C,
	LEFT_FOOT = 0x3779,
	LEFT_CALF = 0xF9BB,
	LEFT_THIGH = 0xE39F
};

void CPed::draw_skeleton(ImColor pizda, const Matrix& ViewMatrix, float thickness, bool lodOptimize, float pDist) {
	if (!ptr || isDead()) return;

	// Simplified LOD Skeleton (> 200m distance for high performance)
	static const int lod_bone_positions[][2] = {
		{ HEAD1, NECK1 },
		{ NECK1, SPINE_ROOT },
		{ NECK1, RIGHT_FOREARM },
		{ RIGHT_FOREARM, RIGHT_HAND },
		{ NECK1, LEFT_FOREARM },
		{ LEFT_FOREARM, LEFT_HAND },
		{ SPINE_ROOT, RIGHT_CALF },
		{ RIGHT_CALF, RIGHT_FOOT },
		{ SPINE_ROOT, LEFT_CALF },
		{ LEFT_CALF, LEFT_FOOT }
	};

	// Detailed Skeleton (<= 200m distance or LOD disabled)
	static const int full_bone_positions[][2] = {
		{ SKULL, HEAD1 },
		{ HEAD1, NECK1 },

		{ NECK1, RIGHT_CLAVICLE },
		{ RIGHT_CLAVICLE, RIGHT_UPPER_ARM },
		{ RIGHT_UPPER_ARM, RIGHT_FOREARM },
		{ RIGHT_FOREARM, RIGHT_HAND },

		{ NECK1, LEFT_CLAVICLE },
		{ LEFT_CLAVICLE, LEFT_UPPER_ARM },
		{ LEFT_UPPER_ARM, LEFT_FOREARM },
		{ LEFT_FOREARM, LEFT_HAND },

		{ NECK1, SPINE3 },
		{ SPINE3, SPINE2 },
		{ SPINE2, SPINE1 },
		{ SPINE1, SPINE0 },
		{ SPINE0, SPINE_ROOT },

		{ SPINE_ROOT, PELVIS },

		{ PELVIS, RIGHT_THIGH },
		{ RIGHT_THIGH, RIGHT_CALF },
		{ RIGHT_CALF, RIGHT_FOOT },
		{ RIGHT_FOOT, RIGHT_TOE },

		{ PELVIS, LEFT_THIGH },
		{ LEFT_THIGH, LEFT_CALF },
		{ LEFT_CALF, LEFT_FOOT },
		{ LEFT_FOOT, LEFT_TOE }
	};

	bool useLOD = (lodOptimize && pDist > 200.f);
	const int(*bones)[2] = useLOD ? lod_bone_positions : full_bone_positions;
	const int num_lines = useLOD ? (sizeof(lod_bone_positions) / sizeof(lod_bone_positions[0]))
		                         : (sizeof(full_bone_positions) / sizeof(full_bone_positions[0]));

	ImDrawList* dl = ImGui::GetBackgroundDrawList();
	float lineThick = ImClamp(thickness, 0.5f, 5.0f);

	std::unordered_map<int, Vector2> screenCache;
	screenCache.reserve(num_lines * 2);

	auto getScreen = [&](int boneId, Vector2& out) -> bool {
		auto it = screenCache.find(boneId);
		if (it != screenCache.end()) {
			out = it->second;
			return true;
		}
		Vector3 worldPos = get_cached_bonePosition((uint16_t)boneId);
		if (worldPos.x == 0.f && worldPos.y == 0.f && worldPos.z == 0.f) return false;

		Vector2 screen;
		if (!WorldToScreen(ViewMatrix, worldPos, screen)) return false;
		screenCache[boneId] = screen;
		out = screen;
		return true;
	};

	for (int i = 0; i < num_lines; ++i) {
		Vector2 screen_1, screen_2;
		if (getScreen(bones[i][0], screen_1) && getScreen(bones[i][1], screen_2)) {
			dl->AddLine(ImVec2(screen_1.x, screen_1.y), ImVec2(screen_2.x, screen_2.y), pizda, lineThick);
		}
	}
}

std::string CPed::GetPlayerName()
{
	return "";
}

int CPed::GetPlayerId()
{
	return -1;
}

std::string CPed::GetPlayerFraction()
{
	return "";
}

bool CPed::IsAdmin()
{
	if (!ptr) return false;
	return g.Admins.count(ptr) > 0;
}
