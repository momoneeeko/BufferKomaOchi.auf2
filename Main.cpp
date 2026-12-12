//----------------------------------------------------------------------------------
//	サンプルフィルタプラグイン(フィルタ効果) for AviUtl ExEdit2
//----------------------------------------------------------------------------------
#include <windows.h>
#include <memory>
#include <algorithm>
#include <vector>
#include <string>
#include <map>

#include "filter2.h"
#include "logger2.h"
#include "config2.h"

CONFIG_HANDLE* config = nullptr;

EXTERN_C __declspec(dllexport) void InitializeConfig(CONFIG_HANDLE* cfg) {
	config = cfg;
}

bool func_proc_video(FILTER_PROC_VIDEO* video);

//---------------------------------------------------------------------
//	フィルタ設定項目定義
//---------------------------------------------------------------------

auto Komaochi = FILTER_ITEM_TRACK(L"コマ落ち", 2.0, 1.0, 100.0, 0.01);
struct Data {
	bool Use = false;
	int Width = 0;
	int Height = 0;
};
auto  KomaCache = FILTER_ITEM_DATA<Data>(L"データ");


void* items[] = {
	&Komaochi, &KomaCache,
	nullptr };

//---------------------------------------------------------------------
//	フィルタプラグイン構造体定義
//---------------------------------------------------------------------
FILTER_PLUGIN_TABLE filter_plugin_table = {
	FILTER_PLUGIN_TABLE::FLAG_VIDEO,	//	フラグ
	L"バッファコマ落ち",					// プラグインの名前
	L"アニメーション効果",					// ラベルの初期値 (nullptrならデフォルトのラベルになります)
	L"バッファコマ落ち ver1.0 By もも猫",	// プラグインの情報
	items,								// 設定項目の定義 (FILTER_ITEM_XXXポインタを列挙してnull終端したリストへのポインタ)
	func_proc_video,					// 画像フィルタ処理関数へのポインタ (FLAG_VIDEOが有効の時のみ呼ばれます)
};

//---------------------------------------------------------------------
//	プラグインDLL初期化関数 (未定義なら呼ばれません)
//---------------------------------------------------------------------
EXTERN_C __declspec(dllexport) bool InitializePlugin(DWORD version) { // versionは本体のバージョン番号
	return true;
}

//---------------------------------------------------------------------
//	プラグインDLL解放関数 (未定義なら呼ばれません)
//---------------------------------------------------------------------
EXTERN_C __declspec(dllexport) void UninitializePlugin() {
}

//---------------------------------------------------------------------
//	フィルタ構造体のポインタを渡す関数
//---------------------------------------------------------------------
EXTERN_C __declspec(dllexport) FILTER_PLUGIN_TABLE* GetFilterPluginTable(void) {
	return &filter_plugin_table;
}

//---------------------------------------------------------------------
//	効果処理
//---------------------------------------------------------------------
struct FrameCache {
	int width = 0;
	int height = 0;
	double Ochi = 1.0;
	double UpdatedFrame = 0.0;
	double UpdateFrame = 0.0;
	int StartFrame = 0;
	int TotalFrame = 0;
	std::vector<PIXEL_RGBA> Pixels;
};
std::map<std::wstring, FrameCache> KomaochiCache;

bool func_proc_video(FILTER_PROC_VIDEO* video) {
	int w = video->object->width;
	int h = video->object->height;
	std::wstring Objectid = std::to_wstring(video->object->id);
	if (w <= 0 || h <= 0) return true;
	if (!KomaochiCache.contains(Objectid)) {
		FrameCache NewCache;
		NewCache.StartFrame = video->object->frame_s;
		NewCache.TotalFrame = video->object->frame_total;
		KomaochiCache.insert(std::make_pair(Objectid, NewCache));
	}

	FrameCache* C = &KomaochiCache.at(Objectid);
	if (C->UpdateFrame <= (double)video->object->frame) {
		C->Pixels.resize((size_t)w * h);
		video->get_image_data(KomaochiCache.at(Objectid).Pixels.data());
		C->width = w;
		C->height = h;
		C->UpdatedFrame = (double)video->object->frame;
		C->UpdateFrame += Komaochi.value;
	}
	else if ((double)video->object->frame < C->UpdatedFrame) {
		C->Pixels.resize((size_t)w * h);
		video->get_image_data(C->Pixels.data());
		C->width = w;
		C->height = h;
		C->UpdatedFrame = (double)video->object->frame;
		C->UpdateFrame = C->UpdatedFrame + Komaochi.value;
	}
	else {
		if (!C->Pixels.empty()) {
			video->set_image_data(C->Pixels.data(), C->width, C->height);
		}
	}

	if (video->object->frame + 1 == video->object->frame_total) {
		KomaochiCache.erase(Objectid);
	}

	int origin_frame = video->object->origin_frame;
	std::erase_if(KomaochiCache, [origin_frame](const auto& element)
		{
			return (origin_frame < element.second.StartFrame ||
				element.second.StartFrame + element.second.TotalFrame <= origin_frame);
		});
	return true;
}