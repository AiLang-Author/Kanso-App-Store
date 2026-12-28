// The half of ZL Equalizer that a host shows.

#include "Controller.h"

#include "EqView.h"
#include "State.h"

#include "base/source/fstring.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>

using namespace Steinberg;
using namespace Steinberg::Vst;

static std::mutex sSoundLock;
static std::map<int64_t, std::weak_ptr<Equalizer>> sSounds;

int64_t
Publish(const std::shared_ptr<Equalizer>& sound)
{
	static int64_t sNext = 1;
	std::lock_guard<std::mutex> lock(sSoundLock);
	for (auto it = sSounds.begin(); it != sSounds.end();)
		it = it->second.expired() ? sSounds.erase(it) : std::next(it);
	sSounds[sNext] = sound;
	return sNext++;
}

std::shared_ptr<Equalizer>
Published(int64_t number)
{
	std::lock_guard<std::mutex> lock(sSoundLock);
	auto it = sSounds.find(number);
	return it == sSounds.end() ? nullptr : it->second.lock();
}

static void
ToHost(const std::string& text, String128 out)
{
	String wide;
	wide.fromUTF8(text.c_str());
	wide.copyTo16(out, 0, 127);
}

// A number that a host shows and reads in the units of the setting.
class Number : public Parameter {
public:
	Number(const TChar* name, int id)
		: Parameter(name, id, nullptr, Normalized(id, About(id).normal))
	{
	}

	void toString(ParamValue normalized, String128 string) const SMTG_OVERRIDE
	{
		const int id = (int)getInfo().id;
		ToHost(ValueText(id, Plain(id, normalized)), string);
	}

	bool fromString(const TChar* string, ParamValue& normalized) const SMTG_OVERRIDE
	{
		String narrow(string);
		narrow.toMultiByte(kCP_Utf8);
		const char* text = narrow.text8();
		char* end;
		double value = strtod(text, &end);
		if (end == text)
			return false;
		const int id = (int)getInfo().id;
		if (About(id).unit[0] == 'H' && strpbrk(end, "kK") != NULL)
			value *= 1000;
		normalized = Normalized(id, value);
		return true;
	}

	ParamValue toPlain(ParamValue normalized) const SMTG_OVERRIDE
	{
		return Plain((int)getInfo().id, normalized);
	}

	ParamValue toNormalized(ParamValue plain) const SMTG_OVERRIDE
	{
		return Normalized((int)getInfo().id, plain);
	}
};

FUnknown*
EqController::Create(void*)
{
	return static_cast<IEditController*>(new EqController);
}

tresult PLUGIN_API
EqController::initialize(FUnknown* context)
{
	tresult result = EditController::initialize(context);
	if (result != kResultOk)
		return result;
	for (int i = 0; i < kSettingCount; i++) {
		const Setting& about = About(i);
		String128 name;
		ToHost(about.name, name);
		if (about.choices.empty()) {
			parameters.addParameter(new Number(name, i));
			continue;
		}
		StringListParameter* list = new StringListParameter(name, i);
		for (const std::string& choice : about.choices) {
			String128 text;
			ToHost(choice, text);
			list->appendString(text);
		}
		const ParamValue normal = Normalized(i, about.normal);
		list->getInfo().defaultNormalizedValue = normal;
		if (i == kBypass)
			list->getInfo().flags |= ParameterInfo::kIsBypass;
		list->setNormalized(normal);
		parameters.addParameter(list);
	}
	for (int i = 0; i < kLookCount; i++)
		fLook[i] = AboutLook(i).normal;
	return kResultOk;
}

tresult PLUGIN_API
EqController::notify(IMessage* message)
{
	int64 number = 0;
	if (message == nullptr || std::strcmp(message->getMessageID(), kSoundMessage) != 0
		|| message->getAttributes()->getInt(kSoundNumber, number) != kResultOk)
		return EditController::notify(message);
	std::atomic_store(&fSound, Published(number));
	return kResultOk;
}

tresult PLUGIN_API
EqController::setComponentState(IBStream* state)
{
	std::vector<double> values;
	if (!ReadState(state, values))
		return kResultFalse;
	for (int i = 0; i < kSettingCount; i++)
		setParamNormalized(i, values[i]);
	return kResultOk;
}

// How the window shows the spectrum.
tresult PLUGIN_API
EqController::setState(IBStream* state)
{
	if (state == nullptr)
		return kInvalidArgument;
	IBStreamer stream(state, kLittleEndian);
	int32 version = 0;
	if (!stream.readInt32(version) || version != kStateVersion)
		return kResultFalse;
	for (int i = 0; i < kLookCount; i++) {
		int32 value = 0;
		if (!stream.readInt32(value))
			break;
		if (value >= 0 && value < (int32)AboutLook(i).choices.size())
			fLook[i] = value;
	}
	return kResultOk;
}

tresult PLUGIN_API
EqController::getState(IBStream* state)
{
	if (state == nullptr)
		return kInvalidArgument;
	IBStreamer stream(state, kLittleEndian);
	bool good = stream.writeInt32(kStateVersion);
	for (int i = 0; i < kLookCount && good; i++)
		good = stream.writeInt32(fLook[i]);
	return good ? kResultOk : kResultFalse;
}

IPlugView* PLUGIN_API
EqController::createView(FIDString name)
{
	if (name == nullptr || std::strcmp(name, ViewType::kEditor) != 0)
		return nullptr;
	return new EqView(this);
}

void
EqController::Turn(int id, double plain)
{
	const double normalized = Normalized(id, plain);
	setParamNormalized(id, normalized);
	performEdit(id, normalized);
	if (id < kGlobalCount)
		return;

	// The filter of the side-chain goes along while it is linked, so that it stays
	// where it is when the link is taken away.
	const int band = BandOf(id);
	const int setting = InBand(id);
	if (Value(Of(band, kLink)) < 0.5 || (setting != kType && setting != kFreq
			&& setting != kQ && setting != kLink))
		return;
	const int type = (int)Value(Of(band, kType));
	if (!HasGain(type))
		return;
	TurnSide(Of(band, kSideType), type == kPeak ? kSideBandPass
		: type == kLowShelf ? kSideLowPass : type == kHighShelf ? kSideHighPass
		: kSideAll);
	TurnSide(Of(band, kSideFreq), Value(Of(band, kFreq)));
	if (type == kPeak)
		TurnSide(Of(band, kSideQ), Value(Of(band, kQ)));
}

void
EqController::TurnSide(int id, double plain)
{
	if (std::fabs(Value(id) - plain) > 1e-6)
		Set(id, plain);
}

void
EqController::Set(int id, double plain)
{
	Begin(id);
	Turn(id, plain);
	End(id);
}

int
EqController::AddBand(int type, double frequency, double gain)
{
	for (int band = 0; band < kBandCount; band++) {
		if (Value(Of(band, kStatus)) > 0.5)
			continue;
		// It may have been used before.
		for (int i = 0; i < kPerBand; i++)
			if (i != kStatus)
				Set(Of(band, i), About(Of(band, i)).normal);
		Set(Of(band, kType), type);
		Set(Of(band, kFreq), frequency);
		Set(Of(band, kGain), HasGain(type) ? gain : 0);
		Set(Of(band, kStatus), kOn);
		return band;
	}
	return -1;
}

void
EqController::RemoveBand(int band)
{
	Set(Of(band, kStatus), kOff);
}

// As in upstream's window: a band that becomes dynamic goes back towards the middle by
// a third of the range, and finds its threshold by itself.
void
EqController::SetDynamic(int band, bool on)
{
	if (on) {
		const double gain = Value(Of(band, kGain));
		const double back = CurveRange(fLook[kCurveRange]) * 0.33;
		Set(Of(band, kTargetGain), gain > 0 ? gain - back : gain + back);
	}
	Set(Of(band, kDynamicBypass), !on);
	Set(Of(band, kLearn), on);
	Set(Of(band, kLink), on);
	Set(Of(band, kDynamic), on);
	if (!on)
		for (int i = kThreshold; i <= kSmooth; i++)
			Set(Of(band, i), About(Of(band, i)).normal);
}

// What was learned becomes the threshold and the knee.
void
EqController::SetLearn(int band, bool on)
{
	const std::shared_ptr<Equalizer> sound = Sound();
	const double threshold = sound ? sound->LearnedThreshold(band) : -40;
	const double knee = sound ? sound->LearnedKnee(band) : 8;
	Set(Of(band, kLearn), on);
	Set(Of(band, kThreshold), on ? About(Of(band, kThreshold)).normal : threshold);
	if (!on)
		Set(Of(band, kKnee), knee);
}

// The host has to make up for a new delay.
void
EqController::CheckLatency()
{
	const std::shared_ptr<Equalizer> sound = Sound();
	if (!sound)
		return;
	const int latency = sound->Latency();
	if (fLatency >= 0 && latency != fLatency && componentHandler != nullptr)
		componentHandler->restartComponent(kLatencyChanged);
	fLatency = latency;
}
