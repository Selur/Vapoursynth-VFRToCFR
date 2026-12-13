#include <string>
#include <vector>

#include "VapourSynth4.h"
#include "VSHelper4.h"

#include "Core.h"
#include "Version.h"

struct VFRToCFRData {
	VSNode *node;
	VSVideoInfo vi;
	std::vector<unsigned int> frameMap;
};

static const VSFrame *VS_CC VFRToCFRGetFrame(int n, int activationReason, void *instanceData, void **frameData, VSFrameContext *frameCtx, VSCore *core, const VSAPI *vsapi) {
	VFRToCFRData *d = static_cast<VFRToCFRData *>(instanceData);

	if (activationReason == arInitial) {
		vsapi->requestFrameFilter(d->frameMap[n], d->node, frameCtx);
	}
	else if (activationReason == arAllFramesReady) {
		const VSFrame *src = vsapi->getFrameFilter(d->frameMap[n], d->node, frameCtx);
		VSFrame *dst = vsapi->copyFrame(src, core);
		VSMap *m = vsapi->getFramePropertiesRW(dst);
		vsapi->freeFrame(src);
		vsapi->mapSetInt(m, "_DurationNum", d->vi.fpsDen, maReplace);
		vsapi->mapSetInt(m, "_DurationDen", d->vi.fpsNum, maReplace);
		return dst;
	}

	return nullptr;
}

static void VS_CC VFRToCFRFree(void *instanceData, VSCore *core, const VSAPI *vsapi) {
	VFRToCFRData *d = static_cast<VFRToCFRData *>(instanceData);
	vsapi->freeNode(d->node);
	delete d;
}

static void VS_CC VFRToCFRCreate(const VSMap *in, VSMap *out, void *userData, VSCore *core, const VSAPI *vsapi) {
	VFRToCFRData d{ vsapi->mapGetNode(in, "clip", 0, 0), {}, {} };
	d.vi = *vsapi->getVideoInfo(d.node);
	int err;

	d.vi.fpsNum = vsapi->mapGetInt(in, "fpsnum", 0, &err);
	d.vi.fpsDen = vsapi->mapGetInt(in, "fpsden", 0, &err);

	bool drop = !!vsapi->mapGetInt(in, "drop", 0, &err);
	if (err)
		drop = true;

	std::string timecodes{ vsapi->mapGetData(in, "timecodes", 0, &err) };

	const std::string error = vfrtocfr::buildFrameMap(timecodes, d.vi.fpsNum, d.vi.fpsDen, drop, d.frameMap);
	if (!error.empty()) {
		vsapi->mapSetError(out, ("VFRToCFR: " + error).c_str());
		vsapi->freeNode(d.node);
		return;
	}

	d.vi.numFrames = static_cast<int>(d.frameMap.size());

	VFRToCFRData *data = new VFRToCFRData{ d };
	VSFilterDependency deps[] = { { data->node, rpGeneral } };
	vsapi->createVideoFilter(out, "VFRToCFR", &data->vi, VFRToCFRGetFrame, VFRToCFRFree, fmParallel, deps, 1, data, core);
}

VS_EXTERNAL_API(void) VapourSynthPluginInit2(VSPlugin *plugin, const VSPLUGINAPI *vspapi) {
	vspapi->configPlugin("blaze.plugin.vfrtocfr", "vfrtocfr", "VFR to CFR Video Converter", VS_MAKE_VERSION(VFRTOCFR_VERSION_MAJOR, VFRTOCFR_VERSION_MINOR), VAPOURSYNTH_API_VERSION, 0, plugin);
	vspapi->registerFunction("VFRToCFR", "clip:vnode;timecodes:data;fpsnum:int;fpsden:int;drop:int:opt;", "clip:vnode;", VFRToCFRCreate, nullptr, plugin);
}
