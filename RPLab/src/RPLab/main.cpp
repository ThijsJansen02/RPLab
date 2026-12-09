

#include <LabCore/LabCoreAPI.h>
#include "views/DSPview.h"
#include <labcore-scene/assets/scene.h>
#include "assets/DataFrame.h"

#include "python/rppython.h"


namespace RPLab {
	PH::bool32 onRenderFilterCreate(Engine::AssetLibrary* assets);
}

using namespace PH::LabCore;


extern "C" {
	_declspec(dllexport) void init(const char* plugindir) {
		LabCore::addView(RPLab::createDSPviewDescription());

		Scene::addComponentDescription(RPLab::FilterArraySceneComponent::createDescription());
		Scene::addComponentDescription(RPLab::DataFrameSceneComponent::createDescription());

		LabCore::getAssetLibrary()->addAssetType(RPLab::FilterArray::createAssetDescription());
		LabCore::getAssetLibrary()->addAssetType(RPLab::DataFrame::createAssetDescription());

		LabCore::addOnRenderCallback(RPLab::onRenderFilterCreate);

		LabCore::addImportAssetCallback(".csv", RPLab::importDataFrameFromCSVcallback);

		RPLab::initRPPython();
	}
}