// MTS-ESP lets another program tune all synthesizers at once. There is none for Kanso,
// so there is never a master.

#pragma once

struct MTSClient;

static inline bool MTS_HasMaster(MTSClient*) { return false; }
static inline double MTS_NoteToFrequency(MTSClient*, char, char) { return 440; }
