// The sound of CHOW Tape.
//
// Copyright (c) 2019-2023 Jatin Chowdhury, GPL 3 (LICENSE). This version for Kanso
// needs no JUCE. The steps and all their numbers are upstream's; what it does
// differently is in the README.

#pragma once

#include "Magnet.h"
#include "Settings.h"
#include "Show.h"

#include <cstdint>

namespace tape {

// The random numbers of JUCE, which are those of java.util.Random.
class Dice {
public:
	void Seed(uint64_t seed) { fSeed = seed; }
	uint32_t Next()
	{
		fSeed = (fSeed * 0x5deece66dULL + 11) & 0xffffffffffffULL;
		return (uint32_t)(fSeed >> 16);
	}
	double Part() { return Next() / 4294967296.0; }		// from 0 to below 1
	int Between(int least, int most)
	{
		return least
			+ (int)(((uint64_t)Next() * (uint32_t)std::max(0, most - least)) >> 32);
	}

private:
	uint64_t	fSeed = 0;
};

// Turns a stage on and off without a click.
class Switch {
public:
	void Init(int length, bool on) { fMix.SetLength(length); fMix.Jump(on); }
	// Whether the stage wakes up now, and has to begin fresh.
	bool Turn(bool on)
	{
		const bool slept = !Awake();
		fMix.Aim(on);
		return slept && on;
	}
	bool Awake() const { return fMix.Goal() > 0 || fMix.Moving(); }
	Pair Blend(Pair off, Pair on) { return off + (on - off) * fMix.Next(); }
	double Next() { return fMix.Next(); }

private:
	Line<double>	fMix;
};

// Bass and treble around a pitch: a shelf of first order.
class Tone {
public:
	void Init(double rate, double low, double high, double pitch);
	void Aim(double low, double high, double pitch);
	void Reset() { fFilter.Reset(); }
	void Process(Pair* x, int count);

private:
	void Update(double low, double high, double pitch);

	double	fRate = 48000;
	Curve	fLow;
	Curve	fHigh;
	Curve	fPitch;
	OnePole	fFilter;
};

class Tape {
public:
	// Has all memory it will ever need after this, but for a change of
	// oversampling: that one is worked out in Init() too.
	// offline: whether the oversampling for a mixdown counts.
	void Init(double rate, bool stereo, bool offline, const float* settings,
		Show* show);

	// Any number of samples. In and out may be the same.
	void Process(const float* const* in, float* const* out, int count,
		const float* settings);

	void SetOffline(bool offline) { fOffline = offline; }

	// In samples. Does not change when stages go on and off.
	static int Latency(double rate, const float* settings);

	// For the test against upstream only: everything that is there on purpose to
	// be better than upstream, and would hide other differences, is off.
	void SetCompare(bool compare) { fCompare = compare; }

private:
	enum { kPiece = 64, kMostStages = 4 };
	enum { kActive, kOther };

	// What can only change in silence.
	struct Form {
		int		factor;		// as the setting: 0 is 1x, 4 is 16x
		bool	linear;
		int		kind;		// STN, V1, or NR8 for the others, which can take over
		bool	midSide;
		bool operator==(const Form&) const = default;
	};

	Form Wanted(const float* settings) const;
	void TakeForm(const Form& form);
	void Reset();
	void Piece(Pair* x, int count);
	bool Dip();

	void Filters(Pair* x, int count);
	void Compress(Pair* x, int count);
	void AimMagnet(bool jump);
	void Magnetize(Pair* x, int count);
	template <int mode> void Solve(Pair* x, int count);
	void ChewOn(Pair* x, int count);
	int DryTime();
	int WetTime();
	void Degrade(Pair* x, int count);
	void Flutter(Pair* x, int count);
	void Loss(Pair* x, int count);
	void MakeLoss(int which);
	void Meters(const Pair* x, int count);

	bool			fCompare = false;
	bool			fStereo = true;
	bool			fOffline = false;
	double			fRate = 48000;
	const float*	fSet = nullptr;
	Show*			fShow = nullptr;
	uint32_t		fClock = 0;		// samples since Init()

	Form			fForm = {};
	Line<double>	fDip;			// the whole sound, down for a new form
	int				fWait = 0;		// samples until it comes up again

	int				fLate = 0;		// of everything
	Delay			fDry;
	Line<double>	fInGain;
	Line<double>	fOutGain;
	Line<double>	fWet;

	Switch			fFilterOn;
	Curve			fLowCut;
	Curve			fHighCut;
	Splitter		fLowSplit;
	Splitter		fHighSplit;
	Delay			fCut;
	Line<double>	fCutBack;

	Line<Pair>		fBalanceIn;
	Line<Pair>		fBalanceOut;
	Tone			fToneIn;
	Tone			fToneOut;

	Switch			fCompOn;
	Delay			fCompPast;
	int				fCompLate = 0;
	Doubler			fCompDoubler;
	PartDelay		fCompAlign;
	Line<double>	fCompAmount;
	Pair			fSlew = Both(1);
	bool			fSlewUp[2] = { true, true };
	bool			fSlewFresh = true;

	Switch			fTapeOn;
	Delay			fTapePast;
	int				fTapeLate = 0;
	Doubler			fDoublers[2][kMostStages];	// for both phases
	PartDelay		fTapeAlign;
	Delay			fTapePad;
	int				fTapePadding = 0;
	Magnet			fMagnet;
	Line<double>	fDrive;
	Line<double>	fWidth;
	Line<double>	fSaturation;
	Curve			fMakeup;
	RumbleCut		fTapeRumble;
	std::vector<Pair> fRoom[kMostStages];

	Switch			fChewOn;
	Dice			fChewDice;
	bool			fCrinkled = false;
	int				fChewCount = 0;
	int				fChewUntil = 0;
	Line<double>	fChewMix;
	Line<double>	fChewPower;
	double			fPower = 0;
	Curve			fChewPitch;
	OnePole			fChewFilter;

	Switch			fDegradeOn;
	Dice			fDegradeDice;
	Dice			fHiss[2];
	int				fDegradeCount = 0;
	double			fPitchDraw[2] = {};
	double			fGainDraw = 0;
	Line<double>	fHissGain;
	Line<double>	fHissEnvelope;
	Curve			fDegradePitch[2];
	OnePole			fDegradeFilter;
	Line<double>	fDegradeGain;
	double			fLevel = 0;
	bool			fLevelUp = true;

	Switch			fFlutterOn;
	Delay			fReel;
	Curve			fFlutterDepth;
	Curve			fWowDepth;
	float			fFlutterPhase[3] = {};
	float			fWowPhase = 0;
	Dice			fDriftDice;
	Dice			fWowDice;
	double			fDrift = 0;
	double			fWander = 0;
	double			fWanderBand = 0;
	double			fWanderLow = 0;
	RumbleCut		fFlutterRumble;

	Switch			fLossOn;
	Delay			fLossPast;
	int				fOrder = 64;
	std::vector<float> fTaps[2];
	std::vector<float> fHeard[2];
	int				fHeardAt = 0;
	TwoPole			fBump[2];
	int				fLossNow = 0;
	int				fLossFade = 0;
	float			fLossMade[4] = {};
	std::vector<double> fCosines;
	std::vector<double> fSpectrum;
	Delay			fSkew;
	Line<double>	fAzimuth[2];

	double			fInPower = 0;
	double			fOutPower = 0;
	int				fWaveStep = 5;
};

}	// namespace tape
