#pragma once
#include <Engine/Engine.h>

#include <Engine/AssetDescription.h>
#include <Engine/AssetLibrary.h>
#include <labcore-scene/assets/SCENE.H>

#define RP_ASSET_DATAFRAME 29865986986789676

namespace RPLab {
	struct DataFrame : public PH::Engine::AssetBase
	{
		static PH::Engine::AssetDescriptionID getAssetDescriptionID() {
			return RP_ASSET_DATAFRAME;
		}

		static const char* getExtension() {
			return ".rpdataframe";
		}

		PH::Engine::ArrayList<PH::real64> dataframe;
		PH::uint32 rowcount;
		PH::uint32 columncount;
		PH::Engine::ArrayList<PH::Engine::String> columnnames;
		PH::Engine::String source_path;

		//static DataFrame create(PH::Base::Array<PH::real64> dataframe);

		static PH::Engine::AssetDescription createAssetDescription();
	};

	DataFrame createDataFrameFromCSVPath(PH::Base::SubString path);

	PH::int32 getColumnIndex(DataFrame* frame, const char* name);

	/// <summary>
	/// imports a data frame into the assetlibrary based on the file path, the assetpath will be assets/dataframes/<filename>.lcdataframe
	/// </summary>
	/// <param name="lib">the asset library that the asset should be added to</param>
	/// <param name="filepath">the filepath of the csv that is the source for the dataframe</param>
	/// <returns></returns>
	DataFrame* importDataFrameFromCSV(PH::Engine::AssetLibrary* lib, const char* filepath);
	PH::bool32 importDataFrameFromCSVcallback(PH::Engine::AssetLibrary* lib, const char* filepath);

	/// <summary>
	/// draws an imgui column selector for the available collumns
	/// </summary>
	/// <param name="label">the label that is attached to the selector</param>
	/// <param name="frame">the data frame that the columns are part of</param>
	/// <param name="current">the currently selected column index</param>
	/// <returns></returns>
	PH::uint32 drawColumnSelector(const char* label, DataFrame* frame, PH::uint32 current);

	//scene component that draws a representation of the filter
	struct DataFrameSceneComponent {

		static const char* getComponentName() {
			return "Data Frame";
		}

		static PH::LabCore::SceneComponentDescription createDescription();
		PH::uint32 xcolumn;
		PH::uint32 ycolumn;

		PH::real64 offsetY;
		PH::bool32 invertY;
		glm::vec4 color;

		DataFrame* frame;
	};

}
