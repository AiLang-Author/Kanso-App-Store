// Not to be compiled with -ffast-math: Clean() has to know what is not a number.

#include "Tape.h"

#include <xmmintrin.h>

namespace tape {

static const double kTone = 18;			// dB, at the ends of Bass and Treble
static const double kBalanceRange = 6;	// dB, at the ends of Balance
static const double kInchPerSecond = 0.0254;	// m/s
static const double kTapeWidth = 0.25 * 0.0254;	// m
// The magnetism comes this much later than the field, in samples.
static const double kTapeLag = 1.4;
// More than anything sensible. What is above did not come from a sound.
static const float kMostIn = 100;
static const double kMostOut = 1e6;
// Of a filter, as a part of the rate.
static const double kMostPitch = 0.45;
// Numbers for Degrade are drawn once in this many samples.
static const int kDegradeEvery = 2048;
static const int kDriftEvery = 512;
// Between the steps of a gliding filter.
static const int kGlideStep = 8;
static const double kLeastDepth = 0.001;

static inline double Gain(double db) { return std::pow(10.0, db / 20); }

static double
OwnLatency(int factor, bool linear)
{
	double latency = 0;
	for (int stage = 0; stage < factor; stage++) {
		Doubler doubler;
		doubler.Init(stage, linear);
		latency += doubler.Latency() / (2 << stage);
	}
	return latency;
}

// Up to a whole number, with enough left for a PartDelay.
static int
Whole(double latency)
{
	return (int)std::floor(latency + 1.617999);
}

static int
CompressorLatency()
{
	static const int kLatency = Whole(OwnLatency(1, false));
	return kLatency;
}

static double
TapeOwnLatency(int factor, bool linear)
{
	static const struct Table {
		Table()
		{
			for (int factor = 0; factor < 5; factor++)
				for (int linear = 0; linear < 2; linear++)
					own[factor][linear] = OwnLatency(factor, linear) + kTapeLag;
		}
		double own[5][2];
	} kTable;
	return kTable.own[factor][linear];
}

// Long enough for the mixdown too, as hosts may not ask again for that.
static int
TapeLatency(const float* set)
{
	int late = Whole(TapeOwnLatency((int)set[kOsFactor], set[kOsMode] != 0));
	if (set[kRenderSame] == 0)
		late = std::max(late, Whole(TapeOwnLatency((int)set[kRenderFactor],
			set[kRenderMode] != 0)));
	return late;
}

static int
LossOrder(double rate)
{
	return std::max(4, (int)(64 * rate / 44100));
}

int
Tape::Latency(double rate, const float* set)
{
	return CompressorLatency() + TapeLatency(set) + LossOrder(rate) / 2;
}

void
Tone::Init(double rate, double low, double high, double pitch)
{
	fRate = rate;
	for (Curve* curve : { &fLow, &fHigh, &fPitch })
		curve->SetLength((int)(rate * 0.05));
	fLow.Jump(low);
	fHigh.Jump(high);
	fPitch.Jump(pitch);
	fFilter.Reset();
	Update(low, high, pitch);
}

void
Tone::Aim(double low, double high, double pitch)
{
	fLow.Aim(low);
	fHigh.Aim(high);
	fPitch.Aim(pitch);
}

void
Tone::Update(double low, double high, double pitch)
{
	const double k = 1 / std::tan(M_PI * std::min(pitch / fRate, kMostPitch));
	const double rho = std::sqrt(low / high);
	const double norm = 1 / (rho * k + 1);
	fFilter.Set(Both((high * rho * k + low) * norm),
		Both((low - high * rho * k) * norm), Both((1 - rho * k) * norm));
}

void
Tone::Process(Pair* x, int count)
{
	for (int i = 0; i < count; i++) {
		if (fLow.Moving() || fHigh.Moving() || fPitch.Moving()) {
			const double low = fLow.Next();
			const double high = fHigh.Next();
			Update(low, high, fPitch.Next());
		}
		x[i] = fFilter.Next(x[i]);
	}
}

Tape::Form
Tape::Wanted(const float* set) const
{
	const bool render = fOffline && set[kRenderSame] == 0;
	return { (int)set[render ? kRenderFactor : kOsFactor],
		set[render ? kRenderMode : kOsMode] != 0, std::max((int)set[kMode], (int)kNR8),
		fStereo && set[kMidSide] != 0 };
}

void
Tape::TakeForm(const Form& form)
{
	fForm = form;
	const double own = TapeOwnLatency(form.factor, form.linear);
	const int whole = Whole(own);
	fTapeAlign.Set(whole - own);
	fTapeLate = std::max(whole, TapeLatency(fSet));
	fTapePadding = fTapeLate - whole;
	fLate = fCompLate + fTapeLate + fOrder / 2;

	fMagnet.SetRate(fRate * (1 << form.factor));
	fMagnet.Reset();
	AimMagnet(true);
	for (Doubler& doubler : fDoublers[form.linear])
		doubler.Reset();
	fTapeAlign.Reset();
	fTapePad.Reset();
	fTapeRumble.Reset();
}

void
Tape::Init(double rate, bool stereo, bool offline, const float* set, Show* show)
{
	fRate = rate;
	fStereo = stereo;
	fOffline = offline;
	fSet = set;
	fShow = show;
	fClock = 0;
	auto time = [rate](double seconds) { return (int)(rate * seconds); };

	fDip.SetLength(time(0.01));
	fDip.Jump(1);
	fWait = 0;

	fCompLate = CompressorLatency();
	fOrder = LossOrder(rate);
	const int tape = Whole(TapeOwnLatency(4, true));
	const int most = fCompLate + tape + fOrder / 2;
	fDry.Init(most);
	fCut.Init(most + kPiece);
	fCompPast.Init(fCompLate);
	fTapePast.Init(tape);
	fTapePad.Init(tape);
	fLossPast.Init(fOrder);
	fReel.Init(16384);
	fSkew.Init((int)(kTapeWidth * kSettings[kSpeed].most * kInchPerSecond * rate)
		+ 8);
	for (int stage = 0; stage < kMostStages; stage++) {
		fDoublers[0][stage].Init(stage, false);
		fDoublers[1][stage].Init(stage, true);
		fRoom[stage].resize(kPiece * (2 << stage));
	}
	fCompDoubler.Init(0, false);
	fCompAlign.Set(fCompLate - OwnLatency(1, false));

	for (Line<double>* line : { &fInGain, &fOutGain, &fWet, &fCutBack,
			&fHissEnvelope })
		line->SetLength(time(0.02));
	fInGain.Jump(Gain(set[kInGain]));
	fOutGain.Jump(Gain(set[kOutGain]));
	fWet.Jump(set[kDryWet]);
	fCutBack.Jump(set[kCutMakeup]);
	fHissEnvelope.Jump(set[kDegradeEnvelope] > 0);

	const int fade = time(0.02);
	fFilterOn.Init(fade, set[kFilterOn] != 0);
	fCompOn.Init(fade, set[kCompOn] != 0);
	fTapeOn.Init(fade, set[kTapeOn] != 0);
	fChewOn.Init(fade, set[kChewOn] != 0);
	fDegradeOn.Init(fade, set[kDegradeOn] != 0);
	fLossOn.Init(fade, set[kLossOn] != 0);
	// Between the two is the way of the tape around the reels.
	fFlutterOn.Init(time(0.05), false);

	fLowCut.SetLength(time(0.05) / kGlideStep);
	fHighCut.SetLength(time(0.05) / kGlideStep);
	fLowCut.Jump(set[kLowCut]);
	fHighCut.Jump(set[kHighCut]);

	const double balance = set[kBalance] * kBalanceRange;
	const Pair in = { Gain(balance), Gain(-balance) };
	const Pair out = { Gain(-balance), Gain(balance) };
	fBalanceIn.SetLength(time(0.05));
	fBalanceOut.SetLength(time(0.05));
	fBalanceIn.Jump(stereo ? in : Both(1));
	fBalanceOut.Jump(stereo && set[kBalanceMakeup] != 0 ? out : Both(1));

	const double low = Gain(set[kToneOn] * set[kBass] * kTone);
	const double high = Gain(set[kToneOn] * set[kTreble] * kTone);
	fToneIn.Init(rate, low, high, set[kToneFreq]);
	fToneOut.Init(rate, 1 / low, 1 / high, set[kToneFreq]);

	fCompAmount.SetLength(time(0.05));
	fCompAmount.Jump(set[kCompAmount]);

	// In samples of the higher rate, whatever that is.
	for (Line<double>* line : { &fDrive, &fWidth, &fSaturation })
		line->SetLength(500);
	fMakeup.SetLength(500);
	fTapeRumble.Init(rate, 35);

	const uint64_t next = fCompare ? 0 : 7919;	// so that no two are the same
	uint64_t seed = 1234;
	for (Dice* dice : { &fChewDice, &fDegradeDice, &fHiss[0], &fHiss[1],
			&fDriftDice, &fWowDice }) {
		dice->Seed(seed);
		seed += next * seed;
	}
	const int draws = (int)std::lround(rate * 512 / 48000);
	fChewMix.SetLength(time(0.01));
	fChewPower.SetLength(time(0.005));
	fChewPitch.SetLength(time(0.02));
	fHissGain.SetLength(draws);
	fDegradeGain.SetLength(draws);
	for (Curve& pitch : fDegradePitch)
		pitch.SetLength(draws);

	fFlutterDepth.SetLength(time(0.05));
	fWowDepth.SetLength(time(0.05));
	std::fill(fFlutterPhase, fFlutterPhase + 3, 0);
	fWowPhase = 0;

	fCosines.resize(fOrder);
	for (int i = 0; i < fOrder; i++)
		fCosines[i] = std::cos(2 * M_PI * i / fOrder);
	fSpectrum.assign(fOrder, 0);
	for (int i = 0; i < 2; i++) {
		// Four taps at a time.
		fTaps[i].assign((fOrder + 3) / 4 * 4, 0);
		fHeard[i].assign(fOrder * 2 + 4, 0);
		fAzimuth[i].SetLength(time(0.05));
	}

	fWaveStep = std::max(1, (int)(rate / 10000));
	fInPower = fOutPower = 0;
	TakeForm(Wanted(set));
	Reset();
}

// Forgets the sound so far, but for the magnet and what is around it.
void
Tape::Reset()
{
	for (Delay* delay : { &fDry, &fCut, &fCompPast, &fTapePast, &fLossPast, &fReel,
			&fSkew })
		delay->Reset();
	fLowSplit.Reset();
	fHighSplit.Reset();
	fToneIn.Reset();
	fToneOut.Reset();
	fCompDoubler.Reset();
	fCompAlign.Reset();
	fSlewFresh = true;

	const float* set = fSet;
	fChewMix.Jump(0);
	fChewPower.Jump(1);
	fPower = 0;
	fChewPitch.Jump(std::min(22000.0, 0.49 * fRate));
	fChewFilter.Reset();
	fCrinkled = false;
	fChewCount = 0;
	fChewUntil = DryTime();

	// Their first numbers are drawn a bit earlier than the next ones, as upstream.
	fDegradeCount = 512;
	fPitchDraw[0] = fPitchDraw[1] = 0;
	fGainDraw = fDegradeDice.Part() - 0.5;
	const double depth = set[kDegradeDepth] * (set[kTenth] != 0 ? 0.1 : 1);
	fHissGain.Jump(0.5 * depth * set[kDegradeAmount]);
	fDegradeGain.Jump(Gain(std::min(3.0, -24 * depth
		+ set[kDegradeVariance] * 36 * fGainDraw)));
	for (Curve& pitch : fDegradePitch)
		pitch.Jump(std::min(200 * std::pow(100.0, 1 - set[kDegradeAmount]),
			0.49 * fRate));
	fDegradeFilter.Reset();
	fLevel = 0;
	fLevelUp = true;

	fFlutterDepth.Jump(kLeastDepth);
	fWowDepth.Jump(kLeastDepth);
	fDrift = 0;
	// Upstream begins at 1, and takes seconds to come down to where it belongs.
	fWander = fCompare ? 1 : std::pow((double)set[kWowVariance], 1.25);
	fWanderBand = 0;
	fWanderLow = fCompare ? 0 : fWander;
	fFlutterRumble.Init(fRate, 15);

	for (std::vector<float>& heard : fHeard)
		std::fill(heard.begin(), heard.end(), 0);
	fHeardAt = 0;
	fLossFade = 0;
	MakeLoss(fLossNow);
	for (int i = 0; i < 2; i++)
		fAzimuth[i].Jump(0);
}

void
Tape::Process(const float* const* in, float* const* out, int count, const float* set)
{
	// The tails of the filters end at 0 and not in numbers that take long to work
	// with.
	const unsigned mode = _mm_getcsr();
	_mm_setcsr(mode | 0x8040);

	fSet = set;
	const int right = fStereo ? 1 : 0;
	Pair x[kPiece];
	for (int at = 0; at < count;) {
		const int size = std::min(count - at, kPiece - (int)(fClock % kPiece));
		for (int i = 0; i < size; i++) {
			const float l = in[0][at + i];
			const float r = in[right][at + i];
			// The other way around for what is not a number.
			x[i][0] = std::fabs(l) <= kMostIn ? l : l > 0 ? kMostIn
				: l < 0 ? -kMostIn : 0;
			x[i][1] = std::fabs(r) <= kMostIn ? r : r > 0 ? kMostIn
				: r < 0 ? -kMostIn : 0;
		}
		Piece(x, size);
		for (int i = 0; i < size; i++) {
			out[0][at + i] = (float)x[i][0];
			if (fStereo)
				out[1][at + i] = (float)x[i][1];
		}
		fClock += size;
		at += size;
	}
	_mm_setcsr(mode);
}

// Takes a new form while nothing is heard. Whether all is silent.
bool
Tape::Dip()
{
	const Form wanted = Wanted(fSet);
	// The length of the padding is a part of the form too.
	const bool same = wanted == fForm && fTapeLate == std::max(TapeLatency(fSet),
		Whole(TapeOwnLatency(fForm.factor, fForm.linear)));
	if (!same) {
		fDip.Aim(0);
		if (!fDip.Moving()) {
			TakeForm(wanted);
			// What is in the delays has to come out first.
			fWait = fLate + (int)(fRate * 0.01);
		}
	} else if (fDip.Goal() == 0 && !fDip.Moving() && fWait <= 0)
		fDip.Aim(1);
	return fDip.Goal() == 0 && !fDip.Moving();
}

void
Tape::Piece(Pair* x, int count)
{
	const float* set = fSet;
	const bool silent = Dip();
	if (silent)
		fWait -= count;

	Pair dry[kPiece];
	fInGain.Aim(Gain(set[kInGain]));
	for (int i = 0; i < count; i++) {
		dry[i] = fDry.Next(x[i], fLate);
		x[i] *= fInGain.Next();
	}
	Filters(x, count);
	double power = 0;
	for (int i = 0; i < count; i++)
		power += x[i][0] * x[i][0] + x[i][1] * x[i][1];
	const double keep = std::exp(-count / (0.3 * fRate));
	fInPower = power / (2 * count) * (1 - keep) + fInPower * keep;

	const double balance = set[kBalance] * kBalanceRange;
	if (fStereo) {
		if (fForm.midSide) {
			const double less = Gain(-3);
			for (int i = 0; i < count; i++)
				x[i] = Pair { x[i][0] + x[i][1], x[i][0] - x[i][1] } * less;
		}
		fBalanceIn.Aim(Pair { Gain(balance), Gain(-balance) });
		for (int i = 0; i < count; i++)
			x[i] *= fBalanceIn.Next();
	}

	const double low = Gain(set[kToneOn] * set[kBass] * kTone);
	const double high = Gain(set[kToneOn] * set[kTreble] * kTone);
	fToneIn.Aim(low, high, set[kToneFreq]);
	fToneIn.Process(x, count);
	Compress(x, count);
	Magnetize(x, count);
	fToneOut.Aim(1 / low, 1 / high, set[kToneFreq]);
	fToneOut.Process(x, count);
	ChewOn(x, count);
	Degrade(x, count);
	Flutter(x, count);
	Loss(x, count);

	if (fStereo) {
		fBalanceOut.Aim(set[kBalanceMakeup] != 0
			? Pair { Gain(-balance), Gain(balance) } : Both(1));
		for (int i = 0; i < count; i++)
			x[i] *= fBalanceOut.Next();
		if (fForm.midSide) {
			const double more = Gain(3) / 2;
			for (int i = 0; i < count; i++)
				x[i] = Pair { x[i][0] + x[i][1], x[i][0] - x[i][1] } * more;
		}
	}

	fCutBack.Aim(set[kCutMakeup]);
	fOutGain.Aim(Gain(set[kOutGain]));
	fWet.Aim(set[kDryWet]);
	bool good = true;
	for (int i = 0; i < count; i++) {
		// The Put() of these is in Filters(), for all samples of the piece.
		x[i] += fCut.Get(fLate + count - 1 - i) * fCutBack.Next();
		x[i] *= fOutGain.Next();
		const double wet = fWet.Next();
		x[i] = (x[i] * wet + dry[i] * (1 - wet)) * fDip.Next();
		good &= std::fabs(x[i][0]) < kMostOut && std::fabs(x[i][1]) < kMostOut;
	}
	if (!good) {
		std::fill(x, x + count, Pair());
		TakeForm(fForm);
		Reset();
	}
	Meters(x, count);
}

void
Tape::Filters(Pair* x, int count)
{
	const float* set = fSet;
	if (fFilterOn.Turn(set[kFilterOn] != 0)) {
		fLowSplit.Reset();
		fHighSplit.Reset();
	}
	if (!fFilterOn.Awake()) {
		for (int i = 0; i < count; i++)
			fCut.Put(Pair());
		return;
	}
	fLowCut.Aim(set[kLowCut]);
	fHighCut.Aim(set[kHighCut]);
	fLowSplit.Set(std::min(fLowCut.Now() / fRate, 0.48));
	fHighSplit.Set(std::min(fHighCut.Now() / fRate, 0.48));
	for (int i = 0; i < count; i++) {
		if ((fClock + i) % kGlideStep == 0
			&& (fLowCut.Moving() || fHighCut.Moving())) {
			fLowSplit.Set(std::min(fLowCut.Next() / fRate, 0.48));
			fHighSplit.Set(std::min(fHighCut.Next() / fRate, 0.48));
		}
		Pair below, above, kept;
		fLowSplit.Next(x[i], below, kept);
		fHighSplit.Next(kept, kept, above);
		const double mix = fFilterOn.Next();
		x[i] += (kept - x[i]) * mix;
		fCut.Put((below + above) * mix);
	}
}

void
Tape::Compress(Pair* x, int count)
{
	const float* set = fSet;
	if (fCompOn.Turn(set[kCompOn] != 0)) {
		fCompDoubler.Reset();
		fCompAlign.Reset();
		fSlewFresh = true;
	}
	if (!fCompOn.Awake()) {
		for (int i = 0; i < count; i++)
			x[i] = fCompPast.Next(x[i], fCompLate);
		return;
	}
	fCompAmount.Aim(set[kCompAmount]);
	// Upstream works these out for the plain rate and uses them at the double one,
	// so they are half as long as they say. The gain rises with Release.
	const double rise = 1 - std::exp(-1000 / (fRate * set[kRelease]));
	const double fall = 1 - std::exp(-1000 / (fRate * set[kAttack]));

	Pair high[kPiece * 2];
	fCompDoubler.Up(x, high, count);
	for (int i = 0; i < count * 2; i++) {
		const double amount = fCompAmount.Next();
		for (int side = 0; side < 2; side++) {
			double gain = 1;
			if (amount > 0) {
				const double db = 20 * std::log10(
					std::max(1e-5, std::fabs(high[i][side])));
				gain = Gain(db < -2 * amount ? amount
					: std::log(db + 2 * amount + 1) - amount - db);
			}
			if (fSlewFresh)
				fSlew[side] = gain;
			const double step = (gain - fSlew[side])
				* (fSlewUp[side] ? rise : fall);
			fSlew[side] += step;
			fSlewUp[side] = step > 0;
			high[i][side] *= std::min(gain, fSlew[side]);
		}
		fSlewFresh = false;
	}
	Pair wet[kPiece];
	fCompDoubler.Down(high, wet, count);
	for (int i = 0; i < count; i++)
		x[i] = fCompOn.Blend(fCompPast.Next(x[i], fCompLate),
			fCompAlign.Next(wet[i]));
}

void
Tape::AimMagnet(bool jump)
{
	const double drive = fSet[kDrive];
	const double width = 1.0f - fSet[kBias];
	const double saturation = fSet[kSaturation];
	const double makeup = (1 + 0.6 * width) / (0.5 + 1.5 * (1 - saturation));
	if (jump) {
		fDrive.Jump(drive);
		fWidth.Jump(width);
		fSaturation.Jump(saturation);
		fMakeup.Jump(makeup);
		fMagnet.Set(drive, width, saturation, fForm.kind == kV1);
		return;
	}
	fDrive.Aim(drive);
	fWidth.Aim(width);
	fSaturation.Aim(saturation);
	fMakeup.Aim(makeup);
}

template <int mode>
void
Tape::Solve(Pair* x, int count)
{
	for (int i = 0; i < count; i++) {
		if (fDrive.Moving() || fWidth.Moving() || fSaturation.Moving()) {
			const double drive = fDrive.Next();
			const double width = fWidth.Next();
			fMagnet.Set(drive, width, fSaturation.Next(),
				fForm.kind == kV1);
		}
		if (fForm.kind == kV1)
			x[i] = fMagnet.Next<mode>(x[i] * 10000) * (1.414 / 10000);
		else
			x[i] = fMagnet.Next<mode>(x[i]) * fMakeup.Next();
	}
}

void
Tape::Magnetize(Pair* x, int count)
{
	const float* set = fSet;
	if (fTapeOn.Turn(set[kTapeOn] != 0))
		TakeForm(fForm);
	if (!fTapeOn.Awake()) {
		for (int i = 0; i < count; i++)
			x[i] = fTapePast.Next(x[i], fTapeLate);
		return;
	}
	AimMagnet(false);
	int mode = std::min((int)set[kMode], (int)kNR8);
	if (fForm.kind != kNR8)
		mode = fForm.kind == kV1 ? kRK4 : kSTN;
	static const double kClip[] = { 8, 10, 12.5, 12.5, 20 };
	const Pair clip = Both(kClip[mode]);

	Pair in[kPiece];
	for (int i = 0; i < count; i++) {
		const Pair small = x[i] < clip ? x[i] : clip;
		in[i] = small > -clip ? small : -clip;
	}
	Doubler* doublers = fDoublers[fForm.linear];
	Pair* now = in;
	int size = count;
	for (int stage = 0; stage < fForm.factor; stage++) {
		doublers[stage].Up(now, fRoom[stage].data(), size);
		now = fRoom[stage].data();
		size *= 2;
	}
	switch (mode) {
		case kRK2:
			Solve<kRK2>(now, size);
			break;
		case kRK4:
			Solve<kRK4>(now, size);
			break;
		case kNR4:
			Solve<kNR4>(now, size);
			break;
		case kNR8:
			Solve<kNR8>(now, size);
			break;
		case kSTN:
			Solve<kSTN>(now, size);
			break;
	}
	for (int stage = fForm.factor - 1; stage >= 0; stage--) {
		size /= 2;
		doublers[stage].Down(now, stage > 0 ? fRoom[stage - 1].data() : in, size);
		now = stage > 0 ? fRoom[stage - 1].data() : in;
	}
	for (int i = 0; i < count; i++) {
		Pair wet = fTapeRumble.Next(in[i]);
		if (!fCompare)
			wet = fTapePad.Next(fTapeAlign.Next(wet), fTapePadding);
		x[i] = fTapeOn.Blend(fTapePast.Next(x[i], fTapeLate), wet);
	}
}

int
Tape::DryTime()
{
	const double often = std::pow((double)fSet[kChewFreq], 0.1);
	const double scale = fRate
		* std::pow(fChewDice.Part() * 2, (double)fSet[kChewVariance]);
	return fChewDice.Between((int)((1 - often) * scale),
		(int)((2 - 1.99 * often) * scale));
}

int
Tape::WetTime()
{
	const double often = std::pow((double)fSet[kChewFreq], 0.1);
	const double start = 0.2 + 0.8 * fSet[kChewDepth];
	const double end = start - (0.001 + 0.01 * fSet[kChewDepth]);
	const double scale = fRate
		* std::pow(fChewDice.Part() * 2, (double)fSet[kChewVariance]);
	return fChewDice.Between((int)((1 - often) * scale),
		(int)((1 - often + start - end * often) * scale));
}

// A low pass of first order at a part of the rate.
static inline void
LowPass(double part, double& b, double& a)
{
	const double c = 1 / std::tan(M_PI * part);
	b = 1 / (c + 1);
	a = (1 - c) * b;
}

// Bits of tape that were eaten by the machine: duller, and with holes in them.
void
Tape::ChewOn(Pair* x, int count)
{
	const float* set = fSet;
	if (fChewOn.Turn(set[kChewOn] != 0)) {
		fChewFilter.Reset();
		fCrinkled = false;
		fChewCount = 0;
		fChewUntil = DryTime();
	}
	if (!fChewOn.Awake())
		return;

	const double depth = set[kChewDepth];
	const double open = std::min(22000.0, 0.49 * fRate);
	const double shut = std::min(open, open - (open - 5000) * depth);
	if (fClock % kPiece == 0) {
		if (set[kChewFreq] == 0) {
			fCrinkled = false;
			fChewCount = fChewUntil;
		} else if (set[kChewFreq] == 1) {
			fCrinkled = true;
			fPower = 3 * depth;
			fChewCount = fChewUntil;
		} else if (fChewCount >= fChewUntil) {
			fChewCount = 0;
			fCrinkled = !fCrinkled;
			if (fCrinkled)
				fPower = (1 + 2 * fChewDice.Part()) * depth;
			fChewUntil = fCrinkled ? WetTime() : DryTime();
		} else
			fPower = (1 + 2 * fChewDice.Part()) * depth;
	}
	fChewCount += count;
	fChewMix.Aim(fCrinkled);
	fChewPower.Aim(1 + fPower);
	fChewPitch.Aim(fCrinkled ? shut : open);

	double b, a;
	LowPass(fChewPitch.Now() / fRate, b, a);
	fChewFilter.Set(Both(b), Both(b), Both(a));
	for (int i = 0; i < count; i++) {
		Pair y = x[i];
		if (fChewMix.Goal() > 0 || fChewMix.Moving()) {
			const double mix = fChewMix.Next();
			const double power = fChewPower.Next();
			for (int side = 0; side < 2; side++) {
				const double hole = std::copysign(
					std::pow(std::fabs(y[side]), power), y[side]);
				y[side] += (hole - y[side]) * mix;
			}
		}
		if (fChewPitch.Moving()) {
			LowPass(fChewPitch.Next() / fRate, b, a);
			fChewFilter.Set(Both(b), Both(b), Both(a));
		}
		x[i] = fChewOn.Blend(x[i], fChewFilter.Next(y));
	}
}

// An old tape: hiss, less treble, and not as loud everywhere.
void
Tape::Degrade(Pair* x, int count)
{
	const float* set = fSet;
	if (fDegradeOn.Turn(set[kDegradeOn] != 0)) {
		fDegradeFilter.Reset();
		fLevel = 0;
	}
	if (!fDegradeOn.Awake())
		return;

	if (fDegradeCount >= kDegradeEvery) {
		for (double& draw : fPitchDraw)
			draw = fDegradeDice.Part() - 0.5;
		fGainDraw = fDegradeDice.Part() - 0.5;
		fDegradeCount = 0;
	}
	fDegradeCount += count;

	const double depth = set[kDegradeDepth] * (set[kTenth] != 0 ? 0.1 : 1);
	const double variance = set[kDegradeVariance];
	const double pitch = 200 * std::pow(100.0, 1 - set[kDegradeAmount]);
	fHissGain.Aim(0.5 * depth * set[kDegradeAmount]);
	fHissEnvelope.Aim(set[kDegradeEnvelope] > 0);
	fDegradeGain.Aim(Gain(std::min(3.0, -24 * depth + variance * 36 * fGainDraw)));
	Pair b, a;
	for (int side = 0; side < 2; side++) {
		fDegradePitch[side].Aim(std::min(0.49 * fRate,
			pitch + variance * pitch / 0.6 * fPitchDraw[side]));
		double b1, a1;
		LowPass(fDegradePitch[side].Now() / fRate, b1, a1);
		b[side] = b1;
		a[side] = a1;
	}
	fDegradeFilter.Set(b, b, a);
	const double rise = 1 - std::exp(-100 / fRate);
	const double fall = 1 - std::exp(-1000 / (fRate * 20
		* std::pow(250.0, 1 - std::pow((double)set[kDegradeEnvelope], 0.8))));

	for (int i = 0; i < count; i++) {
		const double loud = (std::fabs(x[i][0]) + std::fabs(x[i][1])) / 2;
		const double step = (loud - fLevel) * (fLevelUp ? rise : fall);
		fLevel += step;
		fLevelUp = step > 0;
		const double gain = fHissGain.Next()
			* (1 + (fLevel - 1) * fHissEnvelope.Next());
		const Pair hiss = Pair { fHiss[0].Part() - 0.5, fHiss[1].Part() - 0.5 };
		if (fDegradePitch[0].Moving() || fDegradePitch[1].Moving()) {
			for (int side = 0; side < 2; side++) {
				double b1, a1;
				LowPass(fDegradePitch[side].Next() / fRate, b1, a1);
				b[side] = b1;
				a[side] = a1;
			}
			fDegradeFilter.Set(b, b, a);
		}
		const Pair y = fDegradeFilter.Next(x[i] + hiss * gain)
			* fDegradeGain.Next();
		x[i] = fDegradeOn.Blend(x[i], y);
	}
}

static inline void
Turn(float& phase, float step)
{
	phase += step;
	if (phase >= (float)(2 * M_PI))
		phase -= (float)(2 * M_PI);
}

// The motor and the reels do not run evenly. Fast is flutter, slow is wow.
void
Tape::Flutter(Pair* x, int count)
{
	const float* set = fSet;
	const double flutterDepth = std::sqrt(std::pow(set[kFlutterDepth], 3)
		* 81 / 625);
	const double wowDepth = std::pow(set[kWowDepth], 3);
	const bool on = set[kFlutterOn] != 0
		&& (flutterDepth > kLeastDepth || wowDepth > kLeastDepth);
	if (fFlutterOn.Turn(on)) {
		fFlutterRumble.Reset();
		fFlutterDepth.Jump(std::max(kLeastDepth, flutterDepth));
		fWowDepth.Jump(std::max(kLeastDepth, wowDepth));
	}
	if (fClock % kDriftEvery == 0)
		fDrift = std::pow(fDriftDice.Part(), 1.25);

	const float flutterStep = 2 * M_PI * 0.1
		* std::pow(1000.0, (double)set[kFlutterRate]) / fRate;
	const float wowStep = 2 * M_PI * (std::pow(4.5, (double)set[kWowRate]) - 1)
		* (1 + fDrift * set[kWowDrift]) / fRate;
	if (!fFlutterOn.Awake()) {
		for (int i = 0; i < count; i++) {
			for (int k = 0; k < 3; k++)
				Turn(fFlutterPhase[k], flutterStep * (k + 1));
			Turn(fWowPhase, wowStep);
			fReel.Put(x[i]);
		}
		fShow->flutter = fShow->wow = 0;
		return;
	}

	fFlutterDepth.Aim(std::max(kLeastDepth, flutterDepth));
	fWowDepth.Aim(std::max(kLeastDepth, wowDepth));
	// The wander of wow (Ornstein and Uhlenbeck), smoothed at 10 Hz.
	const double most = std::pow((double)set[kWowVariance], 1.25);
	const double pull = (most * 20 + 1) / fRate;
	const double kick = most / std::sqrt(fRate) / 2.33 / M_SQRT2;
	const double g = std::tan(M_PI * 10 / fRate);
	const double h = 1 / (1 + g * (g + M_SQRT2));

	double flutter = 0;
	double wow = 0;
	for (int i = 0; i < count; i++) {
		for (int k = 0; k < 3; k++)
			Turn(fFlutterPhase[k], flutterStep * (k + 1));
		Turn(fWowPhase, wowStep);

		const double radius = std::sqrt(-2 * std::log(1 - fWowDice.Part()));
		fWander += kick * radius * std::sin(2 * M_PI * fWowDice.Part());
		fWander += pull * (most - fWander);
		const double v3 = fWander - fWanderLow;
		const double band = h * fWanderBand + g * h * v3;
		const double low = fWanderLow + g * h * fWanderBand + g * g * h * v3;
		fWanderBand = 2 * band - fWanderBand;
		fWanderLow = 2 * low - fWanderLow;

		// How late the head hears the tape, in samples.
		const double depth = fWowDepth.Next();
		wow = depth * (std::cos(fWowPhase) + low);
		flutter = fFlutterDepth.Next() * -(230 * std::cos(fFlutterPhase[0])
			+ 80 * std::cos(fFlutterPhase[1] + (float)(13 * M_PI / 4))
			+ 99 * std::cos(fFlutterPhase[2] - (float)(M_PI / 10)));
		const double late = std::clamp(1000 * (wow + depth) + flutter + 350, 0.0,
			(double)fReel.Most());
		fReel.Put(x[i]);
		const Pair y = { fReel.Get(late, 0), fReel.Get(late, 1) };
		x[i] = fFlutterOn.Blend(x[i], fFlutterRumble.Next(y));
	}
	fShow->flutter = std::min(1.0, std::fabs(flutter) * 1.3333 / 230);
	fShow->wow = std::min(1.0, std::fabs(wow) * 0.83333);
}

// What gets lost on the way from the tape to the head, as a filter.
void
Tape::MakeLoss(int which)
{
	const double speed = fSet[kSpeed] * kInchPerSecond;
	const double gap = fSet[kGap] * 1e-6;
	const double thickness = fSet[kThickness] * 1e-6;
	const double spacing = fSet[kSpacing] * 1e-6;
	const int half = fOrder / 2;
	for (int k = 0; k < half; k++) {
		const double pitch = std::max(20.0, k * fRate / fOrder);
		const double wave = 2 * M_PI * pitch / speed;	// per meter of tape
		double level = std::exp(-wave * spacing);
		level *= (1 - std::exp(-wave * thickness)) / (wave * thickness);
		level *= std::sin(wave * gap / 2) / (wave * gap / 2);
		fSpectrum[k] = fSpectrum[fOrder - k - 1] = level;
	}
	std::vector<float>& taps = fTaps[which];
	for (int n = 0; n < half; n++) {
		double sum = 0;
		for (int k = 0, turn = 0; k < fOrder; k++) {
			sum += fSpectrum[k] * fCosines[turn];
			turn += n;
			if (turn >= fOrder)
				turn -= fOrder;
		}
		taps[half + n] = taps[half - n] = (float)(sum / fOrder);
	}

	// The bump that a head has at low pitches.
	const double pitch = std::min(speed / (gap * 500), kMostPitch * fRate);
	const double gain = std::sqrt(std::max(1.0,
		1.5 * (1000 - std::fabs(speed / (gap * 500) - 100)) / 1000));
	const double angle = 2 * M_PI * pitch / fRate;
	const double alpha = std::sin(angle) / 4;
	const double middle = -2 * std::cos(angle);
	fBump[which].Set(1 + alpha * gain, middle, 1 - alpha * gain, 1 + alpha / gain,
		middle, 1 - alpha / gain);
	fBump[which].Reset();
	for (int i = 0; i < 4; i++)
		fLossMade[i] = fSet[kSpeed + i];
}

static inline float
Sum(const float* a, const float* taps, int count)
{
	typedef float Four __attribute__((vector_size(16), aligned(4)));
	Four sum = {};
	for (int i = 0; i < count; i += 4)
		sum += *(const Four*)(a + i) * *(const Four*)(taps + i);
	return sum[0] + sum[1] + sum[2] + sum[3];
}

void
Tape::Loss(Pair* x, int count)
{
	const float* set = fSet;
	const int late = fOrder / 2;
	const int fade = std::max(1024, (int)(fRate * 0.02));
	if (fLossOn.Turn(set[kLossOn] != 0)) {
		fLossFade = 0;
		MakeLoss(fLossNow);
	}
	const bool awake = fLossOn.Awake();
	if (awake && fLossFade == 0
		&& !std::equal(fLossMade, fLossMade + 4, set + kSpeed)) {
		MakeLoss(1 - fLossNow);
		fLossFade = fade;
	}
	// The head stands askew, and hears one side of the tape first.
	const double askew = kTapeWidth * std::sin(std::fabs(set[kAzimuth]) * M_PI / 180)
		* set[kSpeed] * kInchPerSecond * fRate;
	fAzimuth[0].Aim(set[kAzimuth] >= 0 ? askew : 0);
	fAzimuth[1].Aim(set[kAzimuth] < 0 ? askew : 0);

	const int size = (int)fTaps[0].size();
	for (int i = 0; i < count; i++) {
		const Pair straight = fLossPast.Next(x[i], late);
		fHeardAt = fHeardAt == 0 ? fOrder - 1 : fHeardAt - 1;
		for (int side = 0; side < 2; side++)
			fHeard[side][fHeardAt] = fHeard[side][fHeardAt + fOrder]
				= (float)x[i][side];
		if (!awake) {
			x[i] = straight;
			fSkew.Put(Pair());
			fAzimuth[0].Next();
			fAzimuth[1].Next();
			continue;
		}
		auto filter = [&](int which) {
			const float* taps = fTaps[which].data();
			return fBump[which].Next(Pair {
				Sum(&fHeard[0][fHeardAt], taps, size),
				Sum(&fHeard[1][fHeardAt], taps, size) });
		};
		Pair y = filter(fLossNow);
		if (fLossFade > 0) {
			y += (filter(1 - fLossNow) - y) * (1 - (double)fLossFade / fade);
			if (--fLossFade == 0)
				fLossNow = 1 - fLossNow;
		}
		if (fStereo) {
			fSkew.Put(y);
			for (int side = 0; side < 2; side++) {
				const double by = fAzimuth[side].Next();
				if (by > 0)
					y[side] = fSkew.Get(by, side);
			}
		}
		x[i] = fLossOn.Blend(straight, y);
	}
}

void
Tape::Meters(const Pair* x, int count)
{
	double power = 0;
	unsigned at = fShow->at.load(std::memory_order_relaxed);
	for (int i = 0; i < count; i++) {
		power += x[i][0] * x[i][0] + x[i][1] * x[i][1];
		if ((fClock + i) % fWaveStep == 0)
			fShow->wave[++at % Show::kWave].store((float)(x[i][0] + x[i][1]) / 2,
				std::memory_order_relaxed);
	}
	fShow->at.store(at, std::memory_order_release);
	const double keep = std::exp(-count / (0.3 * fRate));
	fOutPower = power / (2 * count) * (1 - keep) + fOutPower * keep;
	fShow->in = (float)std::sqrt(fInPower);
	fShow->out = (float)std::sqrt(fOutPower);
}

}	// namespace tape
