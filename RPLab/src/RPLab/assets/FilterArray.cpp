#include "FilterArray.h"
#include <LabCore/LabCoreAPI.h>
#include <Engine/imgui/extensions.h>
#include <labcore-plt/views/PlotView.h>
#include <numbers>

namespace RPLab {

	using namespace PH;

	static void serialize(YAML::Emitter& out, FilterArray* asset) {
		out << YAML::BeginMap;
		out << YAML::Key << "IIRFilters" << YAML::Value << YAML::BeginSeq;

		for (const auto& f : asset->filters) {
			out << YAML::Value;
			serializeIIRFilter(f, out);
		}

		out << YAML::EndSeq;
		out << YAML::EndMap;
	}

	static void deserialize(YAML::Node node, FilterArray* asset) {
		
		asset->filters = Engine::ArrayList<IIRFilter>::create(1);
		if (node["IIRFilters"]) {
			for (auto n : node["IIRFilters"]) {
				asset->filters.pushBack(deserializeIIRFilter(n));
			}
		}
	}

	static void destroy(FilterArray* asset) {
		Engine::ArrayList<IIRFilter>::destroy(&asset->filters);
	}

	FilterArray createFilterArray() {
		FilterArray r;
		r.filters = Engine::ArrayList<IIRFilter>::create(1);

		IIRFilter f{};
		f.type = FilterType::ALLPASS;
		r.filters.pushBack(f);

		return r;
	}

	PH::Engine::AssetDescription FilterArray::createAssetDescription() {
		Engine::AssetDescription d{};
		d.destroy_ = nullptr;
		d.id = FilterArray::getAssetDescriptionID();
		d.extension = FilterArray::getExtension();
		d.localdatasize = sizeof(FilterArray);
		d.serialize_ = (Engine::SerializeAsset)RPLab::serialize;
		d.deserialize_ = (Engine::deserializeAsset)RPLab::deserialize;

		return d;
	}

	bool32 drawFilterArrayUI(FilterArray* filterarray) {
		uint32 i = 0;
		bool32 r = false;

		for (auto& f : filterarray->filters) {
			ImGui::PushID(i);

			char buffer[64];
			sprintf_s(buffer, 64, "Filter %d", i);

			ImGui::SeparatorText(buffer);
			ImGui::SameLine();
			if (ImGui::Button("x"))
			{
				filterarray->filters.remove(i);
			}

			i++;
			r |= drawIIRFilterUI(&f);

			ImGui::PopID();
		}

		ImGui::Separator();

		if (ImGui::Button("Add Filter")) {
			filterarray->filters.pushBack(createAllPassFilter());
		}

		return r;
	}

	//filter array scene component 
	bool32 serializeFAcomponent(YAML::Emitter& out, entt::entity entity, LabCore::Scene* scene) {
		out << YAML::BeginMap;

		auto& FAcomp = scene->registry.get<FilterArraySceneComponent>(entity);

		//if no array is selected there is no filter array
		if (FAcomp.filterarray) {
			out << YAML::Key << "filterarray" << YAML::Value << FAcomp.filterarray->id;
		}

		out << YAML::Key << "drawphase" << YAML::Value << FAcomp.phase;
		out << YAML::Key << "invert" << YAML::Value << FAcomp.invert;
		out << YAML::Key << "offset" << YAML::Value << FAcomp.offset;

		out << YAML::EndMap;
		
		return true;
	}


	bool32 deserializeFAcomponent(YAML::Node in, entt::entity entity, LabCore::Scene* scene) {
		
		FilterArraySceneComponent FAcomp{};
		
		if (in["filterarray"]) {
			FAcomp.filterarray = LabCore::getAssetLibrary()->getLoadedAsset<FilterArray>(in["filterarray"].as<Engine::AssetID>());
		}

		if (in["drawphase"]) {
			FAcomp.phase = in["drawphase"].as<bool32>();
		}

		if (in["invert"]) {
			FAcomp.invert = in["invert"].as<bool32>();
		}

		if (in["offset"]) {
			FAcomp.offset = in["offset"].as<real64>();
		}

		scene->registry.emplace<FilterArraySceneComponent>(entity, FAcomp);
		
		return true;
	}

	bool32 addFAcomponent(entt::entity entity, LabCore::Scene* scene) {
		FilterArraySceneComponent comp{};
		comp.phase = false;
		comp.invert = false;
		comp.offset = 0.0;
		comp.filterarray = nullptr;
		scene->registry.emplace<FilterArraySceneComponent>(entity, comp);
		return true;
	}


	int32 draggingfilter = -1;
	bool32 draggingfilter_antiresonance = false;

	real32 linethickness = 0.7;

	bool32 drawFAcomponentUI(entt::entity entity, LabCore::Scene* scene) {
		auto* FAcomp = &scene->registry.get<FilterArraySceneComponent>(entity);
		FAcomp->filterarray = ImGuiext::assetSelecter<FilterArray>("Filter", FAcomp->filterarray, "Select Filter", LabCore::getAssetLibrary());

		ImGui::DragFloat("Line Thickness", &linethickness, linethickness * 0.01);
		ImGui::Checkbox("Draw Phase", (bool*)&FAcomp->phase);

		return true;
	}

	bool32 hasFAcomponent(entt::entity entity, LabCore::Scene* scene) {
		return scene->registry.any_of<FilterArraySceneComponent>(entity);
	}
	
	//returns the magnitude of the filter at omega
	inline real64 filterMagnitude(real64 omega, const IIRcoefficients_2nd_Order& coeffs) {

		Base::Complex<real64> s = omega * Base::Complex<real64>::i();
		Base::Complex<real64> f = (coeffs.b[0] * s * s + coeffs.b[1] * s + coeffs.b[2]) / (coeffs.a[0] * s * s + coeffs.a[1] * s + coeffs.a[2]);

		return f.modulus();

	}

	//returns the phase in radians at omega
	inline real64 filterPhase(real64 omega, const IIRcoefficients_2nd_Order& coeffs) {

		Base::Complex<real64> s = omega * Base::Complex<real64>::i();
		Base::Complex<real64> f = (coeffs.b[0] * s * s + coeffs.b[1] * s + coeffs.b[2]) / (coeffs.a[0] * s * s + coeffs.a[1] * s + coeffs.a[2]);

		return f.arg();
	}

	//transforms x to the given domain
	static real64 transformScreenSpaceToDomain(real32 x, real32 screensize, real64 domainleft, real64 domainright) {
		real64 domainsize = domainright - domainleft;
		return domainleft + ((x / screensize) * domainsize);
	}

	real32 filterarrayhandlessize = 6.0f;

	static glm::vec2 getWorldSpaceMousePos() {
		glm::vec2 mousepos_ss = LabCore::getViewMousePos();
		glm::vec2 mousepos_ws = LabCorePLT::screenSpaceToWorldSpace(mousepos_ss, LabCore::getCurrentSceneProperties()->cameraproperties.domain, LabCore::getCurrentSceneProperties()->renderproperties.viewportsize);
		return mousepos_ws;
	}

	void drawFilterArrayHandles(FilterArray& filterarray, LabCore::Scene::CameraProperties* cameraproperties, uint32 id) {
		LabCorePLT::PlotView::Settings* settings = LabCorePLT::getCurrentPlotViewSettings();
		Engine::BatchRenderer2D* renderer = LabCore::getRenderer2D();

		Engine::Box2D domain = cameraproperties->domain;

		if ((uint32)settings->selected == id && draggingfilter >= 0) {
			if (!Engine::Events::isMouseButtonPressed(PH_LMBUTTON)) {
				draggingfilter = -1;
			}

			else {
				glm::vec2 mpws = getWorldSpaceMousePos();

				if (settings->logx) {
					mpws.x = Base::powReal32(10.0f, mpws.x);
				}

				if (settings->logy) {
					mpws.y = Base::powReal32(10.0f, mpws.y);
				}

				IIRFilter* filter = &filterarray.filters[draggingfilter];

				if (filter->type == FilterType::NOTCH) {
					filter->params.cqg.cutoff = mpws.x;
					filter->params.cqg.Gain = mpws.y;
				}

				if (filter->type == FilterType::RESONANCE_ANTI_RESONANCE) {
					if (draggingfilter_antiresonance) {
						filter->params.rap.a_cutoff = mpws.x;
						filter->params.rap.a_Qfactor = mpws.y;
					}

					else {
						filter->params.rap.cutoff = mpws.x;
						filter->params.rap.Qfactor = -mpws.y;
					}
				}

			}

		}

		for (auto& f : filterarray.filters) {
			if (f.type == FilterType::NOTCH) {
				glm::vec3 handleposition = { f.params.cqg.cutoff, f.params.cqg.Gain, 2.0f };
				if (settings->logx) {
					handleposition.x = log10f(handleposition.x);
				}

				glm::vec2 radius = glm::inverse(glm::mat2(cameraproperties->worldtoscreen)) * glm::vec2(filterarrayhandlessize);
				renderer->drawCircle(handleposition, 0.0f, radius, id);
			}

			if (f.type == FilterType::RESONANCE_ANTI_RESONANCE) {
				glm::vec2 c1 = { f.params.rap.cutoff, -f.params.rap.Qfactor };
				glm::vec2 c2 = { f.params.rap.a_cutoff, f.params.rap.a_Qfactor };

				if (settings->logx) {
					c1.x = log10f(c1.x);
					c2.x = log10f(c2.x);
				}

				glm::vec2 radius = glm::inverse(glm::mat2(cameraproperties->worldtoscreen)) * glm::vec2(filterarrayhandlessize);
				renderer->drawCircle(glm::vec3(c1, 2.0f), 0.0f, radius, id);
				renderer->drawCircle(glm::vec3(c2, 2.0f), 0.0f, radius, id);
			
			}
		}
	}

	constexpr double PI = std::numbers::pi;

	void drawFilterArray(const FilterArraySceneComponent& filterComponent, LabCore::Scene::Properties* properties) {
		FilterArray* filterarray = filterComponent.filterarray;

		LabCorePLT::PlotView::Settings* settings = LabCorePLT::getCurrentPlotViewSettings();
		Engine::ArrayList<IIRcoefficients_2nd_Order> filtercoeffs = Engine::ArrayList<IIRcoefficients_2nd_Order>::create(filterarray->filters.getCount());

		for (auto& filter : filterarray->filters) {
			filtercoeffs.pushBack(RPLab::getIIRcoefficients(filter));
		}

		Engine::BatchRenderer2D* renderer = LabCore::getRenderer2D();

		const PH::int64 sign = (filterComponent.invert) ? -1 : 1;
		const PH::real64 offset = filterComponent.offset;

		glm::vec2 lastsample = { 0.0, 0.0 };

		uint32 xpixel = 0;
		while (xpixel < (uint32)properties->renderproperties.viewportsize.x) {

			Engine::Box2D domain = properties->cameraproperties.domain;
			real64 x = transformScreenSpaceToDomain(xpixel, properties->renderproperties.viewportsize.x, domain.left, domain.right);

			//if the plot settings are log scale than interpret x as a log value
			real32 x_hz = x;
			if (settings->logx) {
				x_hz = Base::powReal64(10.0f, x_hz);
			}

			glm::vec2 newsample = { 0.0f, 0.0f };
			if (filterComponent.phase) {
				real64 out = 0.0f;
				for (auto& c : filtercoeffs) {
					out -= filterPhase(x_hz, c);
				}
				newsample = { x, sign * 180/PI * out };
			}
			else {
				real64 out = 1.0;
				for (auto& c : filtercoeffs) {
					out *= filterMagnitude(x_hz, c);
				}

				newsample = { x, sign * 20 * log10f(out) + offset };
			}

			//Engine::INFO << "prev: " << lastsample.x << "new: " << newsample.x << "\n";

			renderer->drawLine(lastsample, newsample, 2.0f, linethickness, glm::mat2(properties->cameraproperties.worldtoscreen), glm::vec4(1.0f));

			lastsample = newsample;

			xpixel++;
		}

		Engine::ArrayList<IIRcoefficients_2nd_Order>::destroy(&filtercoeffs);
	}

	static bool32 drawFAcomponent(LabCore::Scene* scene, LabCore::Scene::Properties* properties) {
		for (auto& ent : scene->registry.view<FilterArraySceneComponent>()) {

			auto* FAcomp = &scene->registry.get<FilterArraySceneComponent>(ent);

			if (!FAcomp->filterarray) {
				continue;
			}

			drawFilterArray(*FAcomp, properties);

			if (!FAcomp->phase) {
				drawFilterArrayHandles(*FAcomp->filterarray, &properties->cameraproperties, (uint32)ent);
			}
		}
		return true;
	}



	bool32 inCircle(glm::vec2 pos, glm::vec2 circlecenter, real32 radius) {
		real32 d = glm::length(pos - circlecenter);
		return d < radius;
	}

	real32 dx = 5.0f;

	bool32 mouseOnNotchFilter(const IIRFilter& f, const glm::vec2& mousepos_ss) {
		glm::vec2 pos = { f.params.cqg.cutoff, f.params.cqg.Gain };

		if (LabCorePLT::getCurrentPlotViewSettings()->logx) {
			pos.x = log10f(pos.x);
		}

		pos = LabCore::getCurrentSceneProperties()->cameraproperties.worldtoscreen * glm::vec4(pos, 0.0f, 1.0f);

		if (inCircle(mousepos_ss, pos, filterarrayhandlessize)) {
			return true;
		}
		return false;
	}

	bool32 mouseOnRAPFilter(const IIRFilter& f, const glm::vec2& mousepos_ss, bool32 antiresonance) {
		glm::vec2 c1 = glm::vec2(f.params.rap.cutoff, -f.params.rap.Qfactor);
		glm::vec2 c2 = glm::vec2(f.params.rap.a_cutoff, f.params.rap.a_Qfactor);

		if (LabCorePLT::getCurrentPlotViewSettings()->logx) {
			c1.x = log10f(c1.x);
			c2.x = log10f(c2.x);
		}

		c1 = LabCore::getCurrentSceneProperties()->cameraproperties.worldtoscreen * glm::vec4(c1, 0.0f, 1.0f);
		c2 = LabCore::getCurrentSceneProperties()->cameraproperties.worldtoscreen * glm::vec4(c2, 0.0f, 1.0f);

		if (antiresonance) {
			return inCircle(mousepos_ss, c2, filterarrayhandlessize);
		}

		else {
			return inCircle(mousepos_ss, c1, filterarrayhandlessize);
		}

		return false;
	}

	static bool32 componentOnEvent(entt::entity entity, Scene* sc, const PH::Platform::Event& e) {
		
		auto& comp = sc->registry.get<FilterArraySceneComponent>(entity);
		
		if (e.type == PH_EVENT_TYPE_MOUSEBUTTON_PRESSED) {
			if (e.lparam == PH_LMBUTTON) {

				glm::vec2 mousepos_ss = getViewMousePos();
				draggingfilter = -1;

				uint32 filterindex = 0;
				for (auto& f : comp.filterarray->filters) {
					if (f.type == FilterType::NOTCH) {
						if (mouseOnNotchFilter(f, mousepos_ss)) {
							draggingfilter = filterindex;
							return true;
						}
					}

					if (f.type == FilterType::RESONANCE_ANTI_RESONANCE) {
						if (mouseOnRAPFilter(f, mousepos_ss, false)) {
							draggingfilter = filterindex;
							draggingfilter_antiresonance = false;
							return true;
						}
						if (mouseOnRAPFilter(f, mousepos_ss, true)) {
							draggingfilter = filterindex;
							draggingfilter_antiresonance = true;
							return true;
						}
					}

					filterindex++;
				}
			}
		}

		real32 scrollspeed = 0.001f;

		if (e.type == PH_EVENT_TYPE_MOUSE_SCROLLED) {
			glm::vec2 mousepos_ss = getViewMousePos();
			for (auto& f : comp.filterarray->filters) {
				if (f.type == FilterType::NOTCH) {
					
					if(mouseOnNotchFilter(f, mousepos_ss)) {
						int16 delta = (int16)(void*)e.lparam;
						f.params.cqg.Qfactor += scrollspeed * f.params.cqg.Qfactor * delta;
						return true;
					}
				}
			}

		}

		return false;
	}

	LabCore::SceneComponentDescription FilterArraySceneComponent::createDescription() {
		LabCore::SceneComponentDescription desc{};
		desc.hasComponent_ = hasFAcomponent;
		desc.deserializeComponent_ = deserializeFAcomponent;
		desc.serializeComponent_ = serializeFAcomponent;
		desc.addComponent = addFAcomponent;
		desc.drawUI_ = drawFAcomponentUI;
		desc.drawComponents_ = drawFAcomponent;
		desc.onEvent_ = componentOnEvent;
		desc.name = Engine::String::create(FilterArraySceneComponent::getComponentName());
		return desc;
	}
}