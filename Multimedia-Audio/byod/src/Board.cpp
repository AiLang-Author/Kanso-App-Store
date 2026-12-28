#include "Board.h"

#include "state/ParamForwardManager.h"
#include "state/StateManager.h"
#include "state/presets/PresetManager.h"

#include <future>
#include <thread>

// 60 dB over full scale. The squares of numbers far beyond it are infinite.
static const float kLoudest = 1000;

// JUCE's thread, for as long as there is a board.
class Messages {
public:
	Messages()
	{
		std::promise<void> ready;
		fThread = std::thread([&ready] {
			juce::MessageManager* manager = juce::MessageManager::getInstance();
			manager->setCurrentThreadAsMessageThread();
			ready.set_value();
			manager->runDispatchLoop();
			juce::DeletedAtShutdown::deleteAll();
			juce::MessageManager::deleteInstance();
		});
		ready.get_future().wait();
	}

	~Messages()
	{
		// In JUCE's thread: it still writes into the manager after it told the loop to
		// end, and the end of the loop deletes the manager.
		juce::MessageManager::callAsync([] {
			juce::MessageManager::getInstance()->stopDispatchLoop();
		});
		fThread.join();
	}

	static std::shared_ptr<Messages> Get()
	{
		static std::mutex lock;
		static std::weak_ptr<Messages> current;
		std::lock_guard<std::mutex> locked(lock);
		std::shared_ptr<Messages> messages = current.lock();
		if (!messages) {
			messages = std::make_shared<Messages>();
			current = messages;
		}
		return messages;
	}

private:
	std::thread	fThread;
};

void
Board::Run(const std::function<void()>& work)
{
	juce::MessageManager* manager = juce::MessageManager::getInstanceWithoutCreating();
	if (manager == nullptr)
		return;
	manager->callFunctionOnMessageThread([](void* data) -> void* {
		(*static_cast<const std::function<void()>*>(data))();
		return nullptr;
	}, const_cast<std::function<void()>*>(&work));
}

std::shared_ptr<Board>
Board::Make()
{
	const std::shared_ptr<Messages> messages = Messages::Get();
	Board* board = nullptr;
	Run([&board] { board = new Board; });
	return std::shared_ptr<Board>(board, [messages](Board* old) {
		Run([old] { delete old; });
	});
}

static juce::AudioProcessorValueTreeState::ParameterLayout
Layout()
{
	Parameters all;
	ProcessorChain::createParameters(all);
	return { all.begin(), all.end() };
}

Board::Board()
	:
	AudioProcessor(BusesProperties()
		.withInput("Input", juce::AudioChannelSet::stereo())
		.withOutput("Output", juce::AudioChannelSet::stereo())),
	settings(*this, &undo, juce::Identifier("Parameters"), Layout()),
	store(&undo)
{
	chain = std::make_unique<ProcessorChain>(store, settings, presets, slots,
		[this](int samples) {
			latency = samples;
			dryDelay.setDelay((float)samples);
		});
	slots = std::make_unique<ParamForwardManager>(settings, *chain);
	presets = std::make_unique<PresetManager>(chain.get(), settings);
	state = std::make_unique<StateManager>(settings, *chain, *presets);
	setPlayHead(&tempo);
}

Board::~Board()
{
	// The slots still point at the pedals' controls: they have to let go before the pedals go.
	state.reset();
	slots.reset();
}

void
Board::Init(double rate, int block)
{
	Run([&] {
		setRateAndBufferSizeDetails(rate, block);
		dryDelay.prepare({ rate, (juce::uint32)block, 2 });
		dry.setSize(2, block);
		notes.ensureSize(4096);
		chain->prepare(rate, block);
	});
}

void
Board::Process(float* const* channels, int count, int samples, const MidiEvent* midi,
	int events, bool bypass, double beats)
{
	const juce::ScopedNoDenormals noDenormals;
	notes.clear();
	for (int i = 0; i < events; i++)
		notes.addEvent(midi[i].bytes, 3, midi[i].offset);
	juce::AudioBuffer<float> sound(channels, count, samples);
	// One bad sample would stay in the filters for good.
	chowdsp::BufferMath::sanitizeBuffer<juce::AudioBuffer<float>, float>(sound);
	for (int i = 0; i < count; i++)
		juce::FloatVectorOperations::clip(channels[i], channels[i], -kLoudest, kLoudest,
			samples);

	tempo.beats = beats;
	chain->getPlayheadHelper().process(&tempo, samples);
	dry.makeCopyOf(sound, true);
	juce::dsp::AudioBlock<float> late(dry);
	dryDelay.process(juce::dsp::ProcessContextReplacing<float>(late));

	if (bypass) {
		for (int i = 0; i < count; i++)
			sound.copyFrom(i, 0, dry, i, 0, samples);
		return;
	}
	chain->processAudio(sound, notes);
	if (!chowdsp::BufferMath::sanitizeBuffer<juce::AudioBuffer<float>, float>(sound))
		chain->reset();
}

juce::MemoryBlock
Board::Save()
{
	juce::MemoryBlock data;
	Run([&] { copyXmlToBinary(*state->saveState(), data); });
	return data;
}

bool
Board::Load(const void* data, size_t size)
{
	bool good = false;
	Run([&] {
		const std::unique_ptr<juce::XmlElement> xml = getXmlFromBinary(data, (int)size);
		good = xml != nullptr;
		state->loadState(xml.get(), *slots);
	});
	return good;
}

juce::Optional<juce::AudioPlayHead::PositionInfo>
Board::Tempo::getPosition() const
{
	PositionInfo info;
	info.setBpm(beats.load());
	return info;
}
