// The half of Dexed that a host shows.

#include "Controller.h"

#include "DexedView.h"
#include "State.h"

#include "base/source/fstring.h"

#include <cmath>
#include <cstring>
#include <map>
#include <mutex>

using namespace Steinberg;
using namespace Steinberg::Vst;

static std::mutex sSoundLock;
static std::map<int64_t, std::weak_ptr<Synth>> sSounds;

int64_t
Publish(const std::shared_ptr<Synth>& sound)
{
	static int64_t sNext = 1;
	std::lock_guard<std::mutex> lock(sSoundLock);
	for (auto it = sSounds.begin(); it != sSounds.end();)
		it = it->second.expired() ? sSounds.erase(it) : std::next(it);
	sSounds[sNext] = sound;
	return sNext++;
}

std::shared_ptr<Synth>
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
		: Parameter(name, id, nullptr, Normalized(id, About(id).normal),
			About(id).smooth ? 0 : (int32)(About(id).most - About(id).least))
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
		const int id = (int)getInfo().id;
		double plain;
		if (!ReadValue(id, narrow.text8(), plain))
			return false;
		normalized = Normalized(id, plain);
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

// Something of the MIDI keyboard. A song that is saved while a pedal is down must not
// open with it down, so hosts always read it at rest.
class Wheel : public Parameter {
public:
	Wheel(const TChar* name, int id, double rest)
		: Parameter(name, id, nullptr, rest, 0, ParameterInfo::kIsHidden)
	{
	}

	ParamValue toPlain(ParamValue) const SMTG_OVERRIDE
	{
		return getInfo().defaultNormalizedValue;
	}

	ParamValue toNormalized(ParamValue) const SMTG_OVERRIDE
	{
		return getInfo().defaultNormalizedValue;
	}
};

FUnknown*
DexedController::Create(void*)
{
	return static_cast<IEditController*>(new DexedController);
}

tresult PLUGIN_API
DexedController::initialize(FUnknown* context)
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
		list->setNormalized(normal);
		parameters.addParameter(list);
	}
	for (int id = kMidiFirst; id < kMidiEnd; id++) {
		String128 name;
		ToHost("Keyboard " + std::to_string(id - kMidiFirst + 1), name);
		parameters.addParameter(new Wheel(name, id, id < kMidiBend ? 0
			: 8192.0 / 16383));
	}
	return kResultOk;
}

tresult PLUGIN_API
DexedController::getMidiControllerAssignment(int32 bus, int16 channel, CtrlNumber number,
	ParamID& id)
{
	static const struct { CtrlNumber number; int id; } kAll[] = {
		{ kCtrlModWheel, kMidiWheel }, { kCtrlBreath, kMidiBreath },
		{ kCtrlFoot, kMidiFoot }, { kCtrlPortaTime, kMidiPortaTime },
		{ kCtrlPortaOnOff, kMidiPortaSwitch }, { kCtrlSustainOnOff, kMidiPedal },
		{ kAfterTouch, kMidiTouch }, { kCtrlAllSoundsOff, kMidiSoundOff },
		{ kCtrlResetAllCtrlers, kMidiReset }, { kCtrlAllNotesOff, kMidiNotesOff }
	};
	if (bus != 0 || channel < 0 || channel > 15)
		return kResultFalse;
	if (number == kPitchBend) {
		id = kMidiBend + channel;
		return kResultTrue;
	}
	for (const auto& each : kAll)
		if (each.number == number) {
			id = each.id;
			return kResultTrue;
		}
	return kResultFalse;
}

tresult PLUGIN_API
DexedController::notify(IMessage* message)
{
	int64 number = 0;
	if (message == nullptr || std::strcmp(message->getMessageID(), kSoundMessage) != 0
		|| message->getAttributes()->getInt(kSoundNumber, number) != kResultOk)
		return EditController::notify(message);
	std::atomic_store(&fSound, Published(number));
	return kResultOk;
}

tresult PLUGIN_API
DexedController::setComponentState(IBStream* state)
{
	std::vector<double> values;
	Extra extra;
	if (!ReadState(state, values, extra))
		return kResultFalse;
	for (int i = 0; i < kSettingCount; i++)
		setParamNormalized(i, values[i]);
	return kResultOk;
}

IPlugView* PLUGIN_API
DexedController::createView(FIDString name)
{
	if (name == nullptr || std::strcmp(name, ViewType::kEditor) != 0)
		return nullptr;
	return new DexedView(this);
}

void
DexedController::Turn(int id, double plain)
{
	const double normalized = Normalized(id, plain);
	setParamNormalized(id, normalized);
	performEdit(id, normalized);
}

void
DexedController::Set(int id, double plain)
{
	Begin(id);
	Turn(id, plain);
	End(id);
}

// The voice as it is now, with what was turned.
Voice
DexedController::Current()
{
	Voice voice;
	for (int i = 0; i < kVoiceBytes; i++)
		voice.bytes[i] = (uint8_t)std::lround(Value(i));
	if (const std::shared_ptr<Synth> sound = Sound())
		voice.name = sound->GetExtra().name;
	return voice;
}

unsigned
DexedController::OperatorsOff()
{
	unsigned off = 0;
	for (int i = 0; i < kOperators; i++)
		if (Value(kOperatorOn + i) < 0.5)
			off |= 1 << (kOperators - 1 - i);
	return off;
}

void
DexedController::Open(const Voice& voice, Extra extra)
{
	if (const std::shared_ptr<Synth> sound = Sound())
		sound->Panic();
	for (int i = 0; i < kOutput; i++) {
		const double plain = i < kVoiceBytes ? voice.bytes[i] : 1;
		if (std::fabs(Value(i) - plain) > 1e-6)
			Set(i, plain);
	}
	extra.name = voice.name;
	Keep(extra);
}

void
DexedController::OpenFrom(const Bank& bank, int number)
{
	Extra extra;
	if (const std::shared_ptr<Synth> sound = Sound())
		extra = sound->GetExtra();
	extra.bank = bank;
	extra.number = number;
	Open(bank.Get(number), extra);
}

// These are no settings, so the host has to be told that the song changed.
void
DexedController::Keep(const Extra& extra)
{
	if (const std::shared_ptr<Synth> sound = Sound())
		sound->SetExtra(extra);
	setDirty(true);
}
