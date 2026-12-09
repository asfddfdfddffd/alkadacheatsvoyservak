#pragma once
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#pragma warning(disable: 4996)
#pragma warning(disable: 4311)
#pragma warning(disable: 4302)

#include "../../ImGui/imgui.h"
#include "../../ImGui/imgui_internal.h"
#include <d3d11.h>
#include <string>
#include <vector>

#ifndef xorstr
#define xorstr(x) (x)
#endif

#define FontSize LegacySize
#define InFlags ItemFlags
#define ImGuiWindowFlags_WithoutScrollClamp 0
#define ImGuiButtonFlags_Repeat ImGuiItemFlags_ButtonRepeat

namespace ImGui {
    inline ImU32 GetColorU32(const ImVec4& col, float alpha) {
        return ImGui::GetColorU32(ImVec4(col.x, col.y, col.z, col.w * alpha));
    }
}

class cColors {
public:
	ImVec4 Base = ImColor( 176 , 63 , 155 ); // 75, 70, 175 - 130, 151, 248
	ImVec4 iconColor = ImColor( 9 , 9 , 9 , 255 );
	ImVec4 Base2 = ImColor( 255 , 255 , 255 );
	ImVec4 PrimaryText = ImColor( 200 , 200 , 200 );
	ImVec4 SecundaryText = ImColor( 80 , 80 , 80 );

	ImVec4 FeaturesText = ImColor( 140 , 140 , 140 );
	ImVec4 SecundaryFeaturesText = ImColor( 176 , 63 , 155 );

	ImVec4 BorderCol = ImColor( 32 , 32 , 32 );
	ImVec4 LinesCol = ImColor( 30 , 30 , 30 );
	ImVec4 BackgroundCol = ImColor( 22 , 22 , 24 );

	ImVec4 ChildCol = ImColor( 16 , 16 , 16 );
	ImVec4 ChildBorderCol = ImColor( 20 , 20 , 20 );

	ImVec4 TitleBar = ImColor( 15 , 15 , 18 );
	ImVec4 TitleBarBorder = ImColor( 21 , 21 , 24 );

	ImVec4 SideBar = ImColor( 16 , 16 , 16 );
	ImVec4 SideBarBorder = ImColor( 23 , 23 , 23 );

	ImVec4 ButtonHovered = ImColor( 176 , 63 , 155 , 220 );

	ImVec4 InputBackground = ImColor( 16 , 16 , 16 , 255 );
	ImVec4 InputBorder = ImColor( 22 , 22 , 22 , 255 );

	ImVec4 DarkenColor( const ImVec4& col , float factor ) {
		factor = ImClamp( factor , 0.f , 1.f );
		return ImVec4( col.x * factor , col.y * factor , col.z * factor , col.w );
	}
};

inline cColors g_Col;

class c_globals {
public:
	std::string UserName = "User";
	std::string Role = "Premium";

	HWND g_hCheatWindow = nullptr;
	HWND g_hGameWindow = nullptr;
	ImVec2 g_vGameWindowSize = { 1920, 1080 };
	ImVec2 g_vGameWindowPos = { 0, 0 };

	ImFont* m_FontBig = nullptr;
	ImFont* m_FontBigSmall = nullptr;
	ImFont* m_FontNormal = nullptr;
	ImFont* m_FontSecundary = nullptr;
	ImFont* m_FontSmaller = nullptr;
	ImFont* m_ChangeLogFont = nullptr;
	ImFont* m_DrawFont = nullptr;
	ImFont* m_Expand = nullptr;

	ImFont* FontAwesomeSolid = nullptr;
	ImFont* FontAwesomeSolidSmall = nullptr;
	ImFont* FontAwesomeRegular = nullptr;
	ImFont* FontAwesomeBrands = nullptr;

	ID3D11ShaderResourceView* Logo = nullptr;
	ID3D11ShaderResourceView* decor_background = nullptr;
};

inline c_globals g_Variables;

class c_menu {
public:
	enum PAGES {
		Combat = 0,
		Visuals = 1,
		Local = 2,
		World = 3,
		Settings = 4
	};

	bool IsOpen = true;

	int iTabCount = 0;
	float TabAlpha = 1.0f;
	int iCurrentPage = 0;
	bool IsLogged = true;

	ImVec2 MenuSize { 920, 580 };
};

inline c_menu g_MenuInfo;

