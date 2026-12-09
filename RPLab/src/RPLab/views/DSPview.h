#pragma once
#include <LabCore/LabCoreAPI.h>
#include <labcore-ssh/assets/Connection.h>
#include "../assets/FilterArray.h"
#include <LabCore/View.h>
#include "../assets/DataFrame.h"

using namespace PH;
using namespace PH::LabCore;

namespace RPLab {

	struct DataFrameReference {
		DataFrame* df;

		glm::vec4 displaycolor;

		Engine::UUID phaseentity;
		Engine::UUID magentity;

		PH::real64 magoffsetY;
		PH::bool32 maginvertY;

		uint32 phasecolumn;
		uint32 magcolumn;
	};

	struct DSPview {
		LabCoreSSH::Connection* redpitaya;

		Engine::ArrayList<DataFrameReference> opendataframes;
		
		bool32 firstframe;
		uint32 server;
		
		FilterArray* filterarray;

		PH::LabCore::ViewID phaseview;
		PH::LabCore::ViewID magnitudeview;

		bool autoupdate;
		int32 decimation;
		bool invert;
		real64 offset;
	};

	LabCore::ViewDescription createDSPviewDescription();
}