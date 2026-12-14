#include "DataFrame.h"
#include <labcore-scene/assets/SCENE.H>
#include <imgui.h>
#include <Engine/imgui/extensions.h>
#include <LabCore/LabCoreAPI.h>
#include <labcore-plt/views/PlotView.h>

using namespace PH;
using namespace PH::Engine;

namespace RPLab
{
	static void serialize(YAML::Emitter& out, DataFrame* asset) {
		out << YAML::BeginMap;
		out << YAML::Key << "source" << YAML::Value << asset->source_path.getC_Str();
		out << YAML::EndMap;
	}

	Engine::ArrayList<PH::real64> transpose(Base::Array<real64> in, uint32 xcols, uint32 yrows) {

		auto r = Engine::ArrayList<PH::real64>::create(in.count);
		for (uint32 x = 0; x < xcols; x++) {
			for (uint32 y = 0; y < yrows; y++) {

				r.pushBack(in[x + y * xcols]);

			}
		}
		
		return r;
	}

	int32 getColumnIndex(DataFrame* frame, const char* name) {

		uint32 index = 0;
		for(auto& cname : frame->columnnames) {
			if (Base::stringCompare(cname.getC_Str(), name)) {
				return index;
			}
		}

		return -1;
	}

	DataFrame createDataFrameFromCSVPath(PH::Base::SubString path) {

		PH::Platform::FileBuffer f{};
		if (PH::Platform::loadFile(&f, path.getC_Str())) {

			Engine::ArrayList<Engine::String> columnamesarray = Engine::ArrayList<Engine::String>::create();

			Base::SubString stream = Base::SubString::create((char*)f.data, f.size);

			auto header = stream.getTillLast('%').moveTail(-1);
			stream = stream.getFromLast('%');
			auto columnames = stream.getTill('\n').moveHead(1);

			auto columns = stream.getFrom('\n').moveHead(1);

			sizeptr ncolumns = 0;
			while (true) {
				auto column = columnames.getTill(',');
				if (column.getLength() == 0) {
					break;
				}
				columnames = columnames.getFrom(',').moveHead(1);

				columnamesarray.pushBack(Engine::String::create(column));
				ncolumns++;
			}

			Engine::ArrayList<real64> data = Engine::ArrayList<real64>::create();

			sizeptr rowcount = 0;
			while (true) {

				auto row = columns.getTill('\n');

				if (row.getLength() == 0) {
					break;
				}

				columns = columns.getFrom('\n').moveHead(1);

				rowcount++;

				sizeptr columncount = 0;
				while (true) {
					auto value = row.getTill(',');
					if (row.getLength() == 0) {
						break;
					}

					auto valuestr = Engine::String::create(value);

					row = row.getFrom(',').moveHead(1);

					real64 v = atof(valuestr.getC_Str());
					data.pushBack(v);
					Engine::String::destroy(&valuestr);
				}
			}

			DataFrame result{};
			result.dataframe = transpose(data.getArray(), ncolumns,rowcount);
			result.columnnames = columnamesarray;
			result.rowcount = rowcount;
			result.columncount = ncolumns;
			result.source_path = Engine::String::create(path);
			
			PH::Platform::unloadFile(&f);
			Engine::ArrayList<real64>::destroy(&data);

			return result;
		}


		Engine::WARN << "Failed to create DataFrame from CSV: " << path << "\n";

		DataFrame result;
		result.columncount = 0;
		result.rowcount = 0;
		result.columnnames = Engine::ArrayList<Engine::String>::create(0);
		result.dataframe = Engine::ArrayList<PH::real64>::create(0);
		result.source_path = Engine::String::create(path);
		return result;
	}

	DataFrame* importDataFrameFromCSV(PH::Engine::AssetLibrary* lib, const char* filepath) {

		auto* df = Engine::Allocator::push<DataFrame>(createDataFrameFromCSVPath(Base::SubString::create(filepath)));

		Base::SubString path = Base::SubString::create(filepath);
		auto filename = Engine::String::create(path.getFromLast('/').getTill('.'));
		auto assetpath = Engine::String::create("assets/dataframes/").append(filename).append(DataFrame::getExtension());

		assetpath.replace('\\', '/');

		lib->addAsset<DataFrame>(df, assetpath.getC_Str(), filename.getC_Str(), Engine::AssetFlagsBits::PH_ASSET_SERIALIZABLE)->assetdata;

		Engine::String::destroy(&filename);
		Engine::String::destroy(&assetpath);

		return df;
	}

	bool32 importDataFrameFromCSVcallback(PH::Engine::AssetLibrary* lib, const char* filepath) {

		importDataFrameFromCSV(lib, filepath);
		return true;
	}


	static void deserialize(YAML::Node node, DataFrame* asset) {
		if (node["source"]) {
			asset->source_path = node["source"].as<String>();
		}

		auto src = asset->source_path;

		DataFrame df = createDataFrameFromCSVPath(asset->source_path.getSubString());
		*asset = df;
		asset->source_path = src;
	}

	AssetDescription DataFrame::createAssetDescription() {
		AssetDescription d{};
		d.destroy_ = nullptr;
		d.id = DataFrame::getAssetDescriptionID();
		d.extension = DataFrame::getExtension();
		d.localdatasize = sizeof(DataFrame);
		d.serialize_ = (SerializeAsset)RPLab::serialize;
		d.deserialize_ = (deserializeAsset)RPLab::deserialize;

		return d;
	}

	static void destroy(DataFrame* asset) {
		asset->columnnames.destroy(&asset->columnnames);
		asset->dataframe.destroy(&asset->dataframe);
	}

	//filter array scene component 
	static bool32 serializeComponent(YAML::Emitter& out, entt::entity entity, LabCore::Scene* scene) {
		auto& comp = scene->registry.get<DataFrameSceneComponent>(entity);
		out << YAML::BeginMap;

		out << YAML::Key << "xcolumn" << YAML::Value << comp.xcolumn;
		out << YAML::Key << "ycolumn" << YAML::Value << comp.ycolumn;
		out << YAML::Key << "color" << YAML::Value << comp.color;
		out << YAML::Key << "invertY" << YAML::Value << comp.invertY;
		out << YAML::Key << "offsetY" << YAML::Value << comp.offsetY;

		if (comp.frame) {
			out << YAML::Key << "dataframe" << YAML::Value << comp.frame->id;
		}

		out << YAML::EndMap;

		return true;
	}


	static bool32 deserializeComponent(YAML::Node in, entt::entity entity, LabCore::Scene* scene) {

		DataFrameSceneComponent comp{};
		if (in["xcolumn"]) {
			comp.xcolumn = in["xcolumn"].as<uint32>();
		}

		if (in["ycolumn"]) {
			comp.ycolumn = in["ycolumn"].as<uint32>();
		}

		if (in["color"]) {
			comp.color = in["color"].as<glm::vec4>();
		}

		if (in["offsetY"]) {
			comp.offsetY = in["offsetY"].as<real64>();
		}

		if (in["invertY"]) {
			comp.invertY = in["invertY"].as<bool32>();
		}

		if (in["dataframe"]) {
			comp.frame = LabCore::getAssetLibrary()->getLoadedAsset<DataFrame>(in["dataframe"].as<Engine::AssetID>());
		}


		scene->registry.emplace<DataFrameSceneComponent>(entity, comp);
		return true;
	}

	static bool32 addComponent(entt::entity entity, LabCore::Scene* scene) {
		DataFrameSceneComponent comp{};
		comp.frame = nullptr;
		comp.xcolumn = 0;
		comp.ycolumn = 0;

		scene->registry.emplace<DataFrameSceneComponent>(entity, comp);

		return true;
	}

	uint32 drawColumnSelector(const char* label, DataFrame* frame, uint32 current) {

		uint32 index = 0;

		uint32 selected = current;
		if (ImGui::BeginCombo(label, frame->columnnames[current].getC_Str())) {
			for (auto& name : frame->columnnames) {
				if (ImGui::Selectable(name.getC_Str(), index == current)) {
					selected = index;
				}
				index++;
			}
			ImGui::EndCombo();
		}
		return selected;
	}

	static bool32 drawComponentUI(entt::entity entity, LabCore::Scene* scene) {
		DataFrameSceneComponent& comp = scene->registry.get<DataFrameSceneComponent>(entity);

		auto newselect = ImGuiext::assetSelecter<DataFrame>("Dataframe", comp.frame, "select dataframe", LabCore::getAssetLibrary());
		if (newselect != comp.frame) {
			comp.xcolumn = 0;
			comp.ycolumn = 0;
			comp.frame = newselect;
		}


		if (comp.frame) {
			comp.xcolumn = drawColumnSelector("x column", comp.frame, comp.xcolumn);
			comp.ycolumn = drawColumnSelector("y column", comp.frame, comp.ycolumn);
		}
		return true;
	}

	static bool32 hasComponent(entt::entity entity, LabCore::Scene* scene) {
		return scene->registry.any_of<DataFrameSceneComponent>(entity);
	}

	static real32 thickness = 0.7f;

	static bool32 drawComponent(LabCore::Scene* scene, LabCore::Scene::Properties* properties) {
		LabCorePLT::PlotView::Settings* settings = LabCorePLT::getCurrentPlotViewSettings();

		Engine::BatchRenderer2D* renderer = LabCore::getRenderer2D();

		for (auto ent : scene->registry.view<DataFrameSceneComponent>()) {

			DataFrameSceneComponent& comp = scene->registry.get<DataFrameSceneComponent>(ent);

			if (comp.frame) {
				uint32 samplecount = comp.frame->rowcount;


				if (samplecount <= 1) {
					continue;
				}
				glm::vec2 lastsample = { comp.frame->dataframe[comp.xcolumn * comp.frame->rowcount], comp.frame->dataframe[comp.ycolumn * comp.frame->rowcount] };
				if (settings->logx) {
					lastsample.x = log10(lastsample.x);
				}


				if (comp.invertY) {
					lastsample.y = -lastsample.y;
				}
				lastsample.y += comp.offsetY;

				for (uint32 i = 1; i < samplecount; i++) {
					glm::vec2 sample = { comp.frame->dataframe[comp.xcolumn * comp.frame->rowcount + i], comp.frame->dataframe[comp.ycolumn * comp.frame->rowcount + i] };

					if (settings->logx) {
						sample.x = log10(sample.x);
					}


					if (comp.invertY) {
						sample.y = -sample.y;
					}

					sample.y += comp.offsetY;
					
					renderer->drawLine(lastsample, sample, 4.0f, thickness, glm::mat2(properties->cameraproperties.worldtoscreen), comp.color);

					lastsample = sample;
				}
			}
		}
		return true;
	}

	LabCore::SceneComponentDescription DataFrameSceneComponent::createDescription() {
		LabCore::SceneComponentDescription desc{};
		desc.hasComponent_ = hasComponent;
		desc.deserializeComponent_ = deserializeComponent;
		desc.serializeComponent_ = serializeComponent;
		desc.addComponent = addComponent;
		desc.drawUI_ = drawComponentUI;
		desc.drawComponents_ = drawComponent;
		desc.name = Engine::String::create(DataFrameSceneComponent::getComponentName());
		return desc;
	}
}