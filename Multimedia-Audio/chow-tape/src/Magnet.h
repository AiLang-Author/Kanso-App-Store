// How the tape takes and keeps magnetism: the Jiles-Atherton model of upstream, see
// https://ccrma.stanford.edu/~jatin/420/tape/TapeModel_DAFx.pdf
//
// H is the field of the recording head, M the magnetism that stays in the tape, and
// the names of the other values are those in the paper. Both channels at a time.

#pragma once

#include "Parts.h"
#include "Settings.h"

namespace tape {

// The five numbers per sample that go into a network give the next step of M.
struct Network {
	double	in[5][4];
	double	inBias[4];
	double	between[4][4];
	double	betweenBias[4];
	double	out[4];
	double	outBias;
};

enum { kNetworkWidths = 11, kNetworkSaturations = 21 };
extern const Network kNetworks[kNetworkWidths][kNetworkSaturations];

class Magnet {
public:
	void SetRate(double rate);
	void Reset() { fM = fH = fHd = Pair(); }
	// All from 0 to 1.
	void Set(double drive, double width, double saturation, bool v1);

	// mode: as the setting. V1 is RK4 with other numbers.
	template <int mode> Pair Next(Pair h);

private:
	Pair Change(Pair m, Pair h, Pair hd);
	Pair ChangeOfChange(Pair hd, Pair change) const;
	Pair Learned(Pair h, Pair hd) const;

	double			fT = 1.0 / 48000;	// seconds per sample
	double			fMs = 1;
	double			fA = 0.25;
	double			fK = 0.47875;
	double			fC = 0.17;
	double			fMost = 20;
	const Network*	fNetwork = &kNetworks[0][0];

	Pair			fM = Pair();
	Pair			fH = Pair();
	Pair			fHd = Pair();		// of H, per second

	// Kept from Change() for ChangeOfChange().
	Pair			fCoth;
	Pair			fOverQ;
	Pair			fQ;
	PairMask		fSmall;
	Pair			fSlope;
	Pair			fLack;
	Pair			fActive;
	Pair			fOverF1;
	Pair			fOverF3;
};

}	// namespace tape
