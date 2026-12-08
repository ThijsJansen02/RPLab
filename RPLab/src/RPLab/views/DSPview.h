#pragma once
#include <LabCore/LabCoreAPI.h>
#include <labcore-ssh/assets/Connection.h>
#include "../assets/FilterArray.h"
#include <LabCore/View.h>

using namespace PH;
using namespace PH::LabCore;

namespace RPLab {

	struct DSPview {
		LabCoreSSH::Connection* redpitaya;
		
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