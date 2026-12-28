// BYOD as a VST3 for Kanso: the half that makes the sound, and the list of both.

#include "Controller.h"
#include "State.h"

#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "public.sdk/source/main/pluginfactory.h"
#include "public.sdk/source/vst/vstaudioeffect.h"

#include <algorithm>
#include <cmath>
#include <cstring>

using namespace Steinberg;
using namespace Steinberg::Vst;

static const FUID kProcessorId(0x6a1f3c52, 0x90d74e1b, 0xb35c27e8, 0x41fd06a9);
static const FUID kControllerId(0x2be8470d, 0x1c6a4f93, 0x8e02d5b4, 0x7730c91e);

static const int kMostMidi = 512;	// events in a block

class BoardProcessor : public AudioEffect {
public:
	BoardProcessor()
	{
		setControllerClass(kControllerId);
	}

	static FUnknown* Create(void*)
	{
		return static_cast<IAudioProcessor*>(new BoardProcessor);
	}

	tresult PLUGIN_API initialize(FUnknown* context) SMTG_OVERRIDE
	{
		tresult result = AudioEffect::initialize(context);
		if (result != kResultOk)
			return result;
		addAudioInput(STR16("Input"), SpeakerArr::kStereo);
		addAudioOutput(STR16("Output"), SpeakerArr::kStereo);
		addEventInput(STR16("MIDI"), 16);
		return kResultOk;
	}

	tresult PLUGIN_API connect(IConnectionPoint* other) SMTG_OVERRIDE
	{
		tresult result = AudioEffect::connect(other);
		if (result != kResultOk)
			return result;
		if (IPtr<IMessage> message = owned(allocateMessage())) {
			message->setMessageID(kDeskMessage);
			message->getAttributes()->setInt(kDeskNumber, Publish(fDesk));
			sendMessage(message);
		}
		return kResultOk;
	}

	// A mono track may go in and come out in stereo.
	tresult PLUGIN_API setBusArrangements(SpeakerArrangement* in, int32 ins,
		SpeakerArrangement* out, int32 outs) SMTG_OVERRIDE
	{
		if (ins != 1 || outs != 1
			|| (in[0] != SpeakerArr::kMono && in[0] != SpeakerArr::kStereo)
			|| (out[0] != SpeakerArr::kMono && out[0] != SpeakerArr::kStereo)
			|| (in[0] == SpeakerArr::kStereo && out[0] == SpeakerArr::kMono))
			return kResultFalse;
		return AudioEffect::setBusArrangements(in, ins, out, outs);
	}

	tresult PLUGIN_API canProcessSampleSize(int32 size) SMTG_OVERRIDE
	{
		return size == kSample32 ? kResultTrue : kResultFalse;
	}

	uint32 PLUGIN_API getLatencySamples() SMTG_OVERRIDE
	{
		return (uint32)fDesk->Latency();
	}

	// The longest reverb and echo.
	uint32 PLUGIN_API getTailSamples() SMTG_OVERRIDE
	{
		return (uint32)(5 * processSetup.sampleRate);
	}

	tresult PLUGIN_API setActive(TBool active) SMTG_OVERRIDE
	{
		if (active)
			Restart();
		return AudioEffect::setActive(active);
	}

	tresult PLUGIN_API process(ProcessData& data) SMTG_OVERRIDE
	{
		fMidiCount = 0;
		TakeChanges(data.inputParameterChanges);
		TakeNotes(data.inputEvents);
		if (data.numSamples <= 0 || data.numInputs < 1 || data.numOutputs < 1)
			return kResultOk;
		StartMixdown(data);
		const AudioBusBuffers& in = data.inputs[0];
		AudioBusBuffers& out = data.outputs[0];
		if (in.numChannels < 1 || out.numChannels < 1 || in.channelBuffers32 == nullptr
			|| out.channelBuffers32 == nullptr)
			return kResultOk;
		const int count = std::min<int>(out.numChannels, 2);
		for (int i = 0; i < count; i++) {
			const float* from = in.channelBuffers32[std::min(i, in.numChannels - 1)];
			// Both may be the same place, in either order.
			fIn[i].assign(from, from + data.numSamples);
		}
		for (int i = 0; i < count; i++)
			std::copy_n(fIn[i].data(), data.numSamples, out.channelBuffers32[i]);
		if (data.processContext != nullptr
			&& (data.processContext->state & ProcessContext::kTempoValid) != 0)
			fTempo = data.processContext->tempo;
		std::stable_sort(fMidi, fMidi + fMidiCount,
			[](const MidiEvent& a, const MidiEvent& b) { return a.offset < b.offset; });
		fDesk->Process(out.channelBuffers32, count, data.numSamples, fMidi, fMidiCount,
			fBypass, fTempo);
		out.silenceFlags = 0;
		return kResultOk;
	}

	tresult PLUGIN_API setState(IBStream* state) SMTG_OVERRIDE
	{
		bool bypass = false;
		std::vector<char> board;
		if (!ReadState(state, bypass, board) || !fDesk->Load(board.data(), board.size()))
			return kResultFalse;
		fBypass = bypass;
		return kResultOk;
	}

	tresult PLUGIN_API getState(IBStream* state) SMTG_OVERRIDE
	{
		if (state == nullptr)
			return kInvalidArgument;
		std::vector<char> board = fDesk->Save();
		IBStreamer stream(state, kLittleEndian);
		const int32 size = (int32)board.size();
		return stream.writeInt32(kStateVersion) && stream.writeInt32(fBypass)
			&& stream.writeInt32(size) && stream.writeRaw(board.data(), size) == size
			? kResultOk : kResultFalse;
	}

private:
	void Restart()
	{
		for (std::vector<float>& channel : fIn)
			channel.reserve((size_t)Block());
		fDesk->Init(processSetup.sampleRate, Block());
	}

	int Block() const { return std::max<int>(processSetup.maxSamplesPerBlock, 1); }

	// A host does not stop the plug-in between playing and a mixdown. Without a fresh
	// start echoes and modulation would be somewhere else in each mixdown of a song.
	void StartMixdown(const ProcessData& data)
	{
		const ProcessContext* now = data.processContext;
		const bool runs = data.processMode == kOffline && now != nullptr
			&& (now->state & ProcessContext::kPlaying) != 0;
		if (runs && (!fMixdown || now->projectTimeSamples != fNext))
			fDesk->StartMixdown(processSetup.sampleRate, Block());
		else if (!runs && fMixdown)
			fDesk->EndMixdown();
		fMixdown = runs;
		if (runs)
			fNext = now->projectTimeSamples + data.numSamples;
	}

	void AddMidi(int offset, int status, int first, int second)
	{
		if (fMidiCount < kMostMidi)
			fMidi[fMidiCount++] = { std::max(offset, 0), { (uint8_t)status,
				(uint8_t)std::clamp(first, 0, 127), (uint8_t)std::clamp(second, 0, 127) } };
	}

	void TakeChanges(IParameterChanges* changes)
	{
		const int32 count = changes != nullptr ? changes->getParameterCount() : 0;
		for (int32 i = 0; i < count; i++) {
			IParamValueQueue* queue = changes->getParameterData(i);
			if (queue == nullptr || queue->getPointCount() < 1)
				continue;
			const int id = (int)queue->getParameterId();
			int32 offset;
			ParamValue value;
			if (id >= kFirstController && id < kFirstController + kControllers) {
				for (int32 at = 0; at < queue->getPointCount(); at++)
					if (queue->getPoint(at, offset, value) == kResultTrue)
						AddMidi(offset, 0xb0, id - kFirstController,
							(int)std::lround(value * 127));
				continue;
			}
			if (queue->getPoint(queue->getPointCount() - 1, offset, value)
					!= kResultTrue)
				continue;
			if (id == kBypass)
				fBypass = value > 0.5;
			else
				fDesk->Move(id, (float)value);
		}
	}

	void TakeNotes(IEventList* events)
	{
		const int32 count = events != nullptr ? events->getEventCount() : 0;
		for (int32 i = 0; i < count; i++) {
			Event event;
			if (events->getEvent(i, event) != kResultOk)
				continue;
			if (event.type == Event::kNoteOnEvent)
				AddMidi(event.sampleOffset, 0x90 | (event.noteOn.channel & 15),
					event.noteOn.pitch, (int)std::lround(event.noteOn.velocity * 127));
			else if (event.type == Event::kNoteOffEvent)
				AddMidi(event.sampleOffset, 0x80 | (event.noteOff.channel & 15),
					event.noteOff.pitch, 0);
		}
	}

	std::shared_ptr<Desk>	fDesk = std::make_shared<Desk>();
	std::vector<float>		fIn[2];
	MidiEvent				fMidi[kMostMidi];
	int						fMidiCount = 0;
	bool					fBypass = false;
	double					fTempo = 120;
	bool					fMixdown = false;
	int64					fNext = 0;	// where the mixdown goes on, in samples
};

BEGIN_FACTORY_DEF("ChowDSP", "https://github.com/Chowdhury-DSP/BYOD", "")

DEF_CLASS2(INLINE_UID_FROM_FUID(kProcessorId), PClassInfo::kManyInstances,
	kVstAudioEffectClass, "BYOD", Vst::kDistributable, "Fx|Distortion",
	BYOD_VERSION, kVstVersionString, BoardProcessor::Create)

DEF_CLASS2(INLINE_UID_FROM_FUID(kControllerId), PClassInfo::kManyInstances,
	kVstComponentControllerClass, "BYOD Controller", 0, "",
	BYOD_VERSION, kVstVersionString, BoardController::Create)

END_FACTORY
