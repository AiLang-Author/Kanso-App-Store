// The half of BYOD that a host shows.

#include "Controller.h"

#include "BoardView.h"
#include "State.h"

#include "base/source/fstring.h"

#include <cstring>
#include <map>
#include <mutex>

using namespace Steinberg;
using namespace Steinberg::Vst;

static std::mutex sDeskLock;
static std::map<int64_t, std::weak_ptr<Desk>> sDesks;

int64_t
Publish(const std::shared_ptr<Desk>& desk)
{
	static int64_t sNext = 1;
	std::lock_guard<std::mutex> lock(sDeskLock);
	for (auto it = sDesks.begin(); it != sDesks.end();)
		it = it->second.expired() ? sDesks.erase(it) : std::next(it);
	sDesks[sNext] = desk;
	return sNext++;
}

std::shared_ptr<Desk>
Published(int64_t number)
{
	std::lock_guard<std::mutex> lock(sDeskLock);
	auto it = sDesks.find(number);
	return it == sDesks.end() ? nullptr : it->second.lock();
}

static void
ToHost(const std::string& text, String128 out)
{
	String wide;
	wide.fromUTF8(text.c_str());
	wide.copyTo16(out, 0, 127);
}

// One of the places that a pedal may take. Its texts come from the pedal.
class Place : public Parameter {
public:
	Place(const TChar* name, int id, BoardController* controller)
		: Parameter(name, id), fController(controller)
	{
	}

	void toString(ParamValue normalized, String128 string) const SMTG_OVERRIDE
	{
		const std::shared_ptr<Desk> desk = fController->TheDesk();
		ToHost(desk ? desk->TextOf((int)getInfo().id, (float)normalized) : "", string);
	}

	bool fromString(const TChar* string, ParamValue& normalized) const SMTG_OVERRIDE
	{
		const std::shared_ptr<Desk> desk = fController->TheDesk();
		String narrow(string);
		narrow.toMultiByte(kCP_Utf8);
		float value = 0;
		if (!desk || !desk->ValueOf((int)getInfo().id, narrow.text8(), value))
			return false;
		normalized = value;
		return true;
	}

private:
	BoardController*	fController;
};

FUnknown*
BoardController::Create(void*)
{
	return static_cast<IEditController*>(new BoardController);
}

tresult PLUGIN_API
BoardController::initialize(FUnknown* context)
{
	tresult result = EditController::initialize(context);
	if (result != kResultOk)
		return result;
	StringListParameter* bypass = new StringListParameter(STR16("Bypass"), kBypass);
	bypass->appendString(STR16("Off"));
	bypass->appendString(STR16("On"));
	bypass->getInfo().flags |= ParameterInfo::kIsBypass;
	parameters.addParameter(bypass);
	for (int i = 1; i < Desk::kParameters; i++) {
		String128 name;
		ToHost(i < Desk::kGlobals ? "Setting " + std::to_string(i)
			: "Free " + std::to_string(i - Desk::kGlobals + 1), name);
		parameters.addParameter(new Place(name, i, this));
	}
	for (int i = 0; i < kControllers; i++) {
		String128 name;
		ToHost("MIDI controller " + std::to_string(i), name);
		parameters.addParameter(name, nullptr, 0, 0, ParameterInfo::kIsHidden,
			kFirstController + i);
	}
	return kResultOk;
}

tresult PLUGIN_API
BoardController::terminate()
{
	std::atomic_store(&fDesk, std::shared_ptr<Desk>());
	return EditController::terminate();
}

tresult PLUGIN_API
BoardController::notify(IMessage* message)
{
	int64 number = 0;
	if (message == nullptr || std::strcmp(message->getMessageID(), kDeskMessage) != 0
		|| message->getAttributes()->getInt(kDeskNumber, number) != kResultOk)
		return EditController::notify(message);
	std::atomic_store(&fDesk, Published(number));
	ReadBoard();
	return kResultOk;
}

// The board itself is open by then, by the other half.
tresult PLUGIN_API
BoardController::setComponentState(IBStream* state)
{
	bool bypass = false;
	std::vector<char> board;
	if (!ReadState(state, bypass, board))
		return kResultFalse;
	setParamNormalized(kBypass, bypass);
	ReadBoard();
	return kResultOk;
}

IPlugView* PLUGIN_API
BoardController::createView(FIDString name)
{
	if (name == nullptr || std::strcmp(name, ViewType::kEditor) != 0 || !TheDesk())
		return nullptr;
	return new BoardView(this);
}

tresult PLUGIN_API
BoardController::getMidiControllerAssignment(int32 bus, int16, CtrlNumber controller,
	ParamID& id)
{
	if (bus != 0 || controller < 0 || controller >= kControllers)
		return kResultFalse;
	id = (ParamID)(kFirstController + controller);
	return kResultTrue;
}

void
BoardController::Begin(int parameter)
{
	if (parameter >= 0)
		beginEdit((ParamID)parameter);
}

void
BoardController::Turn(int parameter, float value)
{
	if (parameter < 0)
		return;
	setParamNormalized((ParamID)parameter, value);
	performEdit((ParamID)parameter, value);
}

void
BoardController::End(int parameter)
{
	if (parameter >= 0)
		endEdit((ParamID)parameter);
}

void
BoardController::Set(int parameter, float value)
{
	Begin(parameter);
	Turn(parameter, value);
	End(parameter);
}

void
BoardController::ReadBoard()
{
	const std::shared_ptr<Desk> desk = TheDesk();
	if (!desk)
		return;
	fLayout = desk->Layout();
	const std::vector<Desk::Parameter> all = desk->Parameters();
	for (int i = 1; i < Desk::kParameters; i++) {
		Parameter* parameter = parameters.getParameter((ParamID)i);
		const Desk::Parameter& from = all[(size_t)i];
		ParameterInfo& info = parameter->getInfo();
		ToHost(from.used ? from.name
			: "Free " + std::to_string(i - Desk::kGlobals + 1), info.title);
		info.stepCount = from.steps;
		info.defaultNormalizedValue = from.normal;
		info.flags = from.used ? ParameterInfo::kCanAutomate : ParameterInfo::kIsHidden;
		if (from.used)
			parameter->setNormalized(from.value);
	}
}

void
BoardController::Check()
{
	const std::shared_ptr<Desk> desk = TheDesk();
	if (!desk)
		return;
	int32 changes = 0;
	if (desk->Layout() != fLayout) {
		ReadBoard();
		setDirty(true);
		changes |= kParamTitlesChanged | kParamValuesChanged;
	}
	const int latency = desk->Latency();
	if (fLatency >= 0 && latency != fLatency)
		changes |= kLatencyChanged;
	fLatency = latency;
	if (changes != 0 && componentHandler != nullptr)
		componentHandler->restartComponent(changes);
}
