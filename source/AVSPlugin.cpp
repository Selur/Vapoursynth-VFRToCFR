#include <string>
#include <vector>

#include <avisynth.h>

#include "Core.h"
#include "Version.h"

namespace {

class VFRToCFRAvs : public GenericVideoFilter {
	std::vector<unsigned int> frameMap;
	bool hasV8 = false;

public:
	VFRToCFRAvs(PClip clip, const AVSValue &args, IScriptEnvironment *env) : GenericVideoFilter(clip) {
		if (!vi.HasVideo())
			env->ThrowError("VFRToCFR: the clip has no video.");
		if (!args[1].Defined() || !args[2].Defined() || !args[3].Defined())
			env->ThrowError("VFRToCFR: timecodes, fpsnum and fpsden are required.");

		const int fpsNum = args[2].AsInt();
		const int fpsDen = args[3].AsInt();

		const std::string error = vfrtocfr::buildFrameMap(args[1].AsString(), fpsNum, fpsDen, args[4].AsBool(true), frameMap);
		if (!error.empty())
			env->ThrowError("VFRToCFR: %s", error.c_str());

		// The audio keeps its length; only the video frame rate and frame count change.
		vi.fps_numerator = static_cast<unsigned>(fpsNum);
		vi.fps_denominator = static_cast<unsigned>(fpsDen);
		vi.num_frames = static_cast<int>(frameMap.size());

		try {
			env->CheckVersion(8);
			hasV8 = true;
		} catch (const AvisynthError &) {
			hasV8 = false;
		}
	}

	PVideoFrame __stdcall GetFrame(int n, IScriptEnvironment *env) override {
		if (n < 0)
			n = 0;
		if (n >= vi.num_frames)
			n = vi.num_frames - 1;

		PVideoFrame frame = child->GetFrame(static_cast<int>(frameMap[n]), env);
		if (hasV8) {
			// Only the properties are written; the pixel data stays shared with the source frame.
			env->MakePropertyWritable(&frame);
			AVSMap *props = env->getFramePropsRW(frame);
			env->propSetInt(props, "_DurationNum", vi.fps_denominator, PROPAPPENDMODE_REPLACE);
			env->propSetInt(props, "_DurationDen", vi.fps_numerator, PROPAPPENDMODE_REPLACE);
		}
		return frame;
	}

	int __stdcall SetCacheHints(int cachehints, int frame_range) override {
		return cachehints == CACHE_GET_MTMODE ? MT_NICE_FILTER : 0;
	}
};

AVSValue __cdecl vfrToCfrCreate(AVSValue args, void *userData, IScriptEnvironment *env) {
	return new VFRToCFRAvs(args[0].AsClip(), args, env);
}

}

#ifdef _WIN32
#define VFRTOCFR_AVS_EXPORT extern "C" __declspec(dllexport)
#else
#define VFRTOCFR_AVS_EXPORT extern "C" __attribute__((visibility("default")))
#endif

const AVS_Linkage *AVS_linkage = nullptr;

VFRTOCFR_AVS_EXPORT const char *__stdcall AvisynthPluginInit3(IScriptEnvironment *env, const AVS_Linkage *const vectors) {
	AVS_linkage = vectors;
	env->AddFunction("VFRToCFR", "c[timecodes]s[fpsnum]i[fpsden]i[drop]b", vfrToCfrCreate, nullptr);
	return "VFRToCFR " VFRTOCFR_VERSION;
}
