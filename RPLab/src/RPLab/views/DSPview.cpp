
#include "DSPview.h"
#include <LabCore/LabCoreAPI.h>
#include <Engine/imgui/extensions.h>
#include <labcore-ssh/views/ConnectionView.h>
#include "../assets/DataFrame.h"

#include <LabCore/imgui/extensions.h>

#include <labcore-plt/views/PlotView.h>

#include <labcore-plt/views/PlotView.h>

#include "RpServerConnection.h"


namespace RPLab {

	typedef DSPview View;

	bool32 openFilterCreatePopup = false;

	const char* Biquad4xFilename = "Biquad24bit4x.bit.bin";

	void checkUpdateView(View* dspview, ViewID viewid, bool phase);

	void checkUpdatePlotViews(View* dspview) {
		checkUpdateView(dspview, dspview->phaseview, true);
		checkUpdateView(dspview, dspview->magnitudeview, false);
	}

	void drawServerConnectionUI(View* view) {

		view->redpitaya = PH::ImGuiext::assetSelecter<LabCoreSSH::Connection>("Red Pitaya", view->redpitaya, "Select Connection", LabCore::getAssetLibrary());
		ImGui::SameLine();

		if (ImGui::Button("Create")) {
			LabCoreSSH::openCreateConnectionPopup();
		}

		if (view->redpitaya) {
			if (ImGui::Button("Connect To Server")) {
				closeServerConnection(view->server);
				view->server = connectToServer(view->redpitaya->remoteip.getC_Str(), "");
				if (view->server != 1) {
					sendRunBitFileRequest(Biquad4xFilename, view->server);
				}
			}
			if (ImGui::TreeNodeEx("Server Options")) {

				if (ImGui::Button("Build Server")) {
					buildServerOnRedPitaya("assets/RPserver/", view->redpitaya);
				}

				if (ImGui::Button("Run Server")) {
					runServer(view->redpitaya);
				}

				if (ImGui::Button("Send Server Close")) {
					sendServerClose(view->server);
				}
				ImGui::TreePop();
			}
		}
	}

#define FPGA_SAMPLESPEED 125000000

	static PH::bool32 drawView(View* view) {

		ImGui::SeparatorText("Red Pitaya Server");

		drawServerConnectionUI(view);

		ImGui::SeparatorText("Display Settings");
		
		if (ImGui::TreeNodeEx("Settings")) {
			PH::bool32 updateViews = false;

			LabCore::ViewID oldviewid = view->phaseview;
			view->phaseview = LabCore::ImGuiext::viewSelector("Phase View", view->phaseview, LabCorePLT::PlotView::getViewTypeName());
			updateViews |= view->phaseview != oldviewid;

			oldviewid = view->magnitudeview;
			view->magnitudeview = LabCore::ImGuiext::viewSelector("Magnitude View", view->magnitudeview, LabCorePLT::PlotView::getViewTypeName());
			updateViews |= view->magnitudeview != oldviewid;

			// TODO: add dataframes to plot view
			//auto dataframes = LabCore::getAssetLibrary()->getAllIdentifiersOfType<RPLab::DataFrame>();

			updateViews |= ImGui::Checkbox("Invert Filter", &view->invert);
			{
				checkUpdateView(view, view->phaseview, true);
				checkUpdateView(view, view->magnitudeview, false);
			}

			updateViews |= PH::LabCore::ImGuiext::DragReal64("Offset (Hz)", &view->offset, 5e-3);

			if (updateViews)
			{
				checkUpdateView(view, view->phaseview, true);
				checkUpdateView(view, view->magnitudeview, false);
			}

			ImGui::TreePop();
		}
		
		ImGui::SeparatorText("Filter");
		
		FilterArray* oldfilter = view->filterarray;
		view->filterarray = PH::ImGuiext::assetSelecter("Filter", view->filterarray, "Select Filter", LabCore::getAssetLibrary());
		if (oldfilter != view->filterarray) {
			checkUpdatePlotViews(view);
		}


		ImGui::SameLine();
		if (ImGui::Button("Create New Filter")) {
			openFilterCreatePopup = true;
		}

		if (ImGui::TreeNodeEx("Filter Settings", ImGuiTreeNodeFlags_DefaultOpen)) {
			static int selected = 0;

			ImGui::InputInt("Decimation", &view->decimation);
			ImGui::Checkbox("Auto-Update", &view->autoupdate);
			ImGui::SameLine();
			if (ImGui::Button("Update Filter")) {
				sendFilterArrayToServer24Bit(view->server, *view->filterarray, FPGA_SAMPLESPEED / view->decimation);
			}

			// Select filter channel (routes other channel as feedthrough) - FPGA impl. uses two bits to switch input and/or output. b'00 switches neither, b'11 switches both.
			Engine::ArrayList<CoefficientWritePair> writes = Engine::ArrayList<CoefficientWritePair>::create(1);
			if (ImGui::RadioButton("CH1", &selected, 0))
			{
				writes.pushBack({ (uint32)0, (uint32)0 });
				sendCoefficientsToServer(view->server, writes.getArray());
			}
			ImGui::SameLine();
			if (ImGui::RadioButton("CH2", &selected, 1))
			{
				writes.pushBack({ (uint32)0, (uint32)3 });
				sendCoefficientsToServer(view->server, writes.getArray());
			}
			Engine::ArrayList<CoefficientWritePair>::destroy(&writes);

			ImGui::TreePop();
		}

		bool32 invalid = false;

		if (view->filterarray) {
			invalid |= drawFilterArrayUI(view->filterarray);
		}

		if (invalid && view->autoupdate) {
			sendFilterArrayToServer24Bit(view->server, *view->filterarray, FPGA_SAMPLESPEED / view->decimation);
		}

		return true;
	}


	PH::bool32 onRenderFilterCreate(Engine::AssetLibrary* assets) {

		if (openFilterCreatePopup) {
			ImGui::OpenPopup("Create Filter");
			openFilterCreatePopup = false;
		}


		Platform::setCurrentDirectory(PH::LabCore::getCurrentProjectDir());
		ImGuiIO& io = ImGui::GetIO();

		ImGui::SetNextWindowSize(ImVec2(600, 400), ImGuiCond_Appearing);
		ImGui::SetNextWindowPos(
			ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f),
			ImGuiCond_Appearing,
			ImVec2(0.5f, 0.5f)
		);

		if (ImGui::BeginPopupModal("Create Filter", nullptr, ImGuiWindowFlags_NoResize)) {
			static Engine::String directory = Engine::String::create("assets/IIRFilters");
			static Engine::String name = Engine::String::create("filter");
			
			PH::ImGuiext::FilePath("Directory", &directory, "", LabCore::getCurrentProjectDir().getC_Str(), PH_DIALOG_PATHMUSTEXIST);
			PH::ImGuiext::Input("Filename", &name);


			if (ImGui::Button("Create")) {
				directory.replace('\\', '/');
				Engine::String filepath = Engine::String::create(directory.getC_Str()).append("/").append(name.getC_Str());
				Base::setExtension(&filepath, FilterArray::getExtension());

				FilterArray* f = Engine::Allocator::push(createFilterArray());

				LabCore::getAssetLibrary()->addAsset(f, filepath.getC_Str(), name.getC_Str(), Engine::AssetFlagsBits::PH_ASSET_SERIALIZABLE);
				ImGui::CloseCurrentPopup();
			}

			ImGui::SameLine();
			if (ImGui::Button("Cancel"))
			{
				ImGui::CloseCurrentPopup();
			}

			ImGui::EndPopup();
		}

		return true;
	}

	static PH::bool32 updateView(View* view) {

		if (view->firstframe) {
			view->firstframe = false;
			checkUpdatePlotViews(view);
		}
		return true;
	}

	static PH::bool32 instantiateView(View* view) {
		*view = View{};
		
		view->redpitaya = nullptr;
		view->server = 0;
		view->filterarray = nullptr;
		view->decimation = 1;
		view->autoupdate = false;
		view->invert = false;
		view->offset = 0.0;
		view->firstframe = true;
		return true;
	}

	static PH::bool32 destroyView(View* data) {
		closeServerConnection(data->server);
		return true;
	}

	static PH::bool32 ViewOnEvent(View* data, const PH::Platform::Event& e) {
		return true;
	}

	static LabCorePLT::PlotView* getPlotView(ViewID viewid) {
		LabCore::ViewInstance* plotviewinst = LabCore::getViewInstanceWithID(viewid);

		if (!plotviewinst) {
			return nullptr;
		}

		if (!plotviewinst->instancedata) {
			return nullptr;
		}

		LabCorePLT::PlotView* plotview = (LabCorePLT::PlotView*)plotviewinst->instancedata;
		return plotview;
	}

	const char* filterarray_entity_tag = "filterarray";

	void checkUpdateView(View* dspview, ViewID viewid, bool phase) {
		LabCorePLT::PlotView* plotview = getPlotView(viewid);
		if (!plotview) {
			return;
		}
		
		entt::entity ent = LabCore::getEntityByTag(&plotview->scene, filterarray_entity_tag);

		if (ent == entt::null) {
			ent = LabCore::createEntity(&plotview->scene, filterarray_entity_tag);
		}

		if (!LabCore::hasComponent<FilterArraySceneComponent>(&plotview->scene, ent)) {
			LabCore::addComponent<FilterArraySceneComponent>(&plotview->scene, ent, {});
		}

		FilterArraySceneComponent* comp = &LabCore::getComponent<FilterArraySceneComponent>(&plotview->scene, ent);

		comp->filterarray = dspview->filterarray;
		comp->phase = phase;
		comp->invert = dspview->invert;
		comp->offset = dspview->offset;
	}

	static PH::bool32 deserializeView(View* data, const YAML::Node& node) {
		
		instantiateView(data);

		if (node["SSHconnection"]) {
			data->redpitaya = LabCore::getAssetLibrary()->getLoadedAsset<LabCoreSSH::Connection>(node["SSHconnection"].as<Engine::AssetID>());
		}

		if (node["FilterArray"]) {
			data->filterarray = LabCore::getAssetLibrary()->getLoadedAsset<FilterArray>(node["FilterArray"].as<Engine::AssetID>());
		}

		if (node["decimation"]) {
			data->decimation = node["decimation"].as<int32>();
		}

		if (node["autoupdate"]) {
			data->autoupdate = node["autoupdate"].as<bool>();
		}

		if (node["invert"]) {
			data->invert = node["invert"].as<bool>();
		}

		if (node["offset"]) {
			data->offset = node["offset"].as<real64>();
		}

		if (node["phaseview"]) {
			data->phaseview = node["phaseview"].as<LabCore::ViewID>();
		}

		if (node["magview"]) {
			data->magnitudeview = node["magview"].as<LabCore::ViewID>();
		}

		return true;
	}

	static PH::bool32 serializeView(View* view, YAML::Emitter& out) {
		out << YAML::BeginMap;
		if (view->redpitaya) {
			out << YAML::Key << "SSHconnection" << YAML::Value << view->redpitaya->id;
		}

		if (view->filterarray) {
			out << YAML::Key << "FilterArray" << YAML::Value << view->filterarray->id;
		}

		out << YAML::Key << "phaseview" << YAML::Value << view->phaseview;
		out << YAML::Key << "magview" << YAML::Value << view->magnitudeview;

		out << YAML::Key << "decimation" << YAML::Value << view->decimation;
		out << YAML::Key << "autoupdate" << YAML::Value << view->autoupdate;
		out << YAML::Key << "invert" << YAML::Value << view->invert;
		out << YAML::Key << "offset" << YAML::Value << view->offset;

		out << YAML::EndMap;
		return true;
	}

	LabCore::ViewDescription createDSPviewDescription() {
		LabCore::ViewDescription d{};
		d.draw_ = (LabCore::ViewDrawFunction)drawView;
		d.onUpdate_ = (LabCore::ViewOnUpdateFunction)updateView;
		d.onEvent_ = (LabCore::ViewOnEventFunction)ViewOnEvent;

		d.destroy_ = (LabCore::ViewDestroyFunction)destroyView;
		d.instantiate_ = (LabCore::ViewInstantiateFunction)instantiateView;

		d.serialize_ = (LabCore::ViewSerializeFunction)serializeView;
		d.deserialize_ = (LabCore::ViewDeserializeFunction)deserializeView;

		d.windowpadding = { 5,5 };
		d.windowflags = 0;

		d.name = Engine::String::create("Red Pitaya DSP");
		d.instancedatasize = sizeof(View);

		return d;
	}
}