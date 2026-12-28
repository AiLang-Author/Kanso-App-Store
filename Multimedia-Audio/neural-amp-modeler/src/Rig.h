// The way of the sound: input, gate, amp, tone controls, cab, output. This is what
// NeuralAmpModeler.cpp of the original does, without iPlug. The parts themselves are the
// classes of the original.

#pragma once

#include "Settings.h"

#include <atomic>
#include <memory>
#include <mutex>
#include <string>

class ResamplingNAM;

class Rig {
public:
	Rig();
	~Rig();

	// Any thread may call these. Values are plain ones, such as dB.
	void Set(int id, double value);
	double Get(int id) const { return fValues[id]; }

	// These take their time, so they are not for the thread of the sound. The old file stays
	// in use until the new one is ready, or when that has a problem. An empty path takes the
	// file out. The answer is the problem, or empty.
	std::string LoadAmp(const std::string& path);
	std::string LoadCab(const std::string& path);
	// Frees what the sound no longer uses, and sets the size of a slimmable amp.
	void Tidy();
	// Also makes the rig forget everything it heard.
	void Reset(double rate);

	struct Info {
		std::string	amp;		// the files, also when they could not be opened
		std::string	cab;
		std::string	ampProblem;
		std::string	cabProblem;
		double		rate = 0;	// 0: there is no amp
		bool		slim = false;
		bool		loudness = false;
		bool		inputLevel = false;
		bool		outputLevel = false;
	};
	Info About() const;
	// Whether this file is in use, as it is on the disk now.
	bool Has(bool cab, const std::string& path) const;
	// Notes a file that a song asks for but that cannot be used.
	void Miss(bool cab, const std::string& path, const std::string& problem);

	int Latency() const { return fLatency; }
	int Tail() const { return fTail; }

	// For the thread of the sound. One or two channels each.
	void Process(const double* const* in, int ins, double* const* out, int outs,
		int frames);

	// The highest level since the last call. 0: input, 1: left, 2: right.
	double TakePeak(int which) { return fPeak[which].exchange(0); }

private:
	struct Cab {
		std::unique_ptr<ResamplingNAM>	model;
		// For the right side, when a stereo amp plays through a mono cab.
		std::unique_ptr<ResamplingNAM>	right;
		bool							wav = false;
	};
	struct Parts;

	void TakeNew();
	void SetGains();
	void SetTiming(const ResamplingNAM* amp, const ResamplingNAM* cab);
	void ProcessPiece(const double* const* in, int ins, double* const* out, int outs,
		int frames);
	void Peak(int which, const double* samples, int frames);

	std::atomic<double>				fValues[kSettingCount];
	std::atomic<bool>				fChanged{true};
	std::atomic<bool>				fToneChanged{true};
	std::atomic<bool>				fSlimChanged{false};

	std::unique_ptr<Parts>			fParts;
	std::unique_ptr<ResamplingNAM>	fAmp;
	Cab								fCab;
	double							fInputGain = 1;
	double							fOutputGain = 1;

	// The lock is for what follows. The sound does not wait for it, it takes new parts a
	// little later then. Used ones go the same way back.
	mutable std::mutex				fLock;
	std::unique_ptr<ResamplingNAM>	fNextAmp;
	Cab								fNextCab;
	bool							fAmpWaits = false;
	bool							fCabWaits = false;
	double							fRate = 48000;
	Info							fInfo;
	std::string						fStamp[2];		// of the amp and the cab

	std::atomic<int>				fLatency{0};
	std::atomic<int>				fTail{0};
	std::atomic<double>				fPeak[3] = {};
};
