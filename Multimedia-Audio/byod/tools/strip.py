"""Copy BYOD's sources without the functions that make JUCE controls.

Also mends the mistakes of upstream that are listed in FIXES.

The window of this port is src/BoardView.cpp. In upstream's pedals the window code is
one function each, getCustomComponents(), which here only says that there is nothing.

usage: strip.py UPSTREAM OUT
"""
import os
import re
import sys

# Only window, and replaced in src.
LEFT_OUT = ('NetlistViewer.h', 'NetlistViewer.cpp', 'AmpIRsSelector.cpp')

# file: (what upstream has, what it must be). Each must be there exactly once.
FIXES = {
    # The capacitors were stored as resistors, so a saved board sounded different
    # when it was opened again: opening sets every circuit part.
    'KingOfToneDrive.cpp': [(
        """        "C3",
        [this] (const netlist::CircuitQuantity& self)
        {
            components.R4 = """,
        """        "C3",
        [this] (const netlist::CircuitQuantity& self)
        {
            components.C3 = """)],
    'TubeScreamerTone.cpp': [(
        """        "C7",
        [this] (const netlist::CircuitQuantity& self)
        {
            for (auto& wdfModel : wdf)
                wdfModel.R12_C7.setResistanceValue""",
        """        "C7",
        [this] (const netlist::CircuitQuantity& self)
        {
            for (auto& wdfModel : wdf)
                wdfModel.R12_C7.setCapacitanceValue""")],
    # The tuner took whole samples for a period, and one too many: 880 Hz was 14 cents flat.
    # This looks for the peak between the samples.
    'Tuner.h': [(
        'chowdsp::TunerProcessor<float> tuner;',
        'chowdsp::TunerProcessor<float> tuner;\n        double rate = 48000.0;')],
    'Tuner.cpp': [
        ('    tuner.prepare (sampleRate);\n',
         '    tuner.prepare (sampleRate);\n    rate = sampleRate;\n'),
        ('    curFreqHz = (double) tuner.getCurrentFrequencyHz();\n',
         '''    const auto rough = (double) tuner.getCurrentFrequencyHz();
    const auto size = tuner.getAutocorrelationSize();
    auto peak = roundToInt (rate / rough) - 1;
    if (rough <= 1.0 || peak < 2 || peak + 1 >= size)
    {
        curFreqHz = rough;
        return;
    }
    const auto likeness = [x = data.getReadPointer (0), size] (int lag)
    {
        // Divided by the strength of both pieces, or the ends of the buffer pull low notes off.
        const auto n = size - lag;
        const auto dot = [n] (const float* a, const float* b)
        { return (double) chowdsp::FloatVectorOperations::innerProduct (a, b, n); };
        return dot (x, x + lag) / std::sqrt (dot (x, x) * dot (x + lag, x + lag) + 1.0e-20);
    };
    // The rough one is early on low notes: climb to the top from there.
    auto before = likeness (peak - 1), at = likeness (peak), after = likeness (peak + 1);
    for (int steps = peak / 32 + 2; steps > 0 && peak > 2 && peak + 2 < size; --steps)
    {
        if (after > at)
        {
            before = at;
            at = after;
            after = likeness (++peak + 1);
        }
        else if (before > at)
        {
            after = at;
            at = before;
            before = likeness (--peak - 1);
        }
        else
            break;
    }
    const auto bend = before - 2.0 * at + after;
    const auto shift = bend < 0.0 ? jlimit (-1.0, 1.0, 0.5 * (before - after) / bend) : 0.0;
    curFreqHz = rate / (peak + shift);
'''),
        # A new note shows at once; only the small movements within a note are smoothed.
        ('    freqValSmoother.setTargetValue (curFreqHz.load());\n',
         '''    const auto now = curFreqHz.load();
    if (std::abs (now / freqValSmoother.getCurrentValue() - 1.0) > 0.02)
        freqValSmoother.setCurrentAndTargetValue (now);
    else
        freqValSmoother.setTargetValue (now);
''')],
    # These keep a number between two calls, so that the same "Random Seed" made
    # another pedal each time.
    'RONN.cpp': [
        ('static std::normal_distribution<float> gaussian',
         'std::normal_distribution<float> gaussian'),
        ('[&generator] (double)', '[&generator, &gaussian] (double)'),
        ('static std::normal_distribution<float> normal',
         'std::normal_distribution<float> normal')],
    # The circuit starts up with this buffer, which held whatever was in memory.
    'CryBaby.cpp': [(
        'levelOutBuffer.setSize (1, samplesPerBlock);',
        'levelOutBuffer.setSize (1, samplesPerBlock);\n    levelOutBuffer.clear();')],
    # The impulse response was still on its way when the sound started, so the start of
    # a mixdown was never the same. Preparing waits for what was asked for before.
    'AmpIRs.cpp': [(
        'parameterChanged (irTag, vts.getRawParameterValue (irTag)->load());\n}',
        'parameterChanged (irTag, vts.getRawParameterValue (irTag)->load());\n'
        '    convolution.prepare (spec);\n}')],
    'LofiIrs.cpp': [(
        'vts.getRawParameterValue (LofiIRTags::irTag)->load());\n',
        'vts.getRawParameterValue (LofiIRTags::irTag)->load());\n'
        '    convolution.prepare (spec);\n')],
    # The reverbs drew new delays each time they were prepared, so that no two
    # mixdowns of a song were the same. Now the draw starts again in each pedal.
    'chowdsp_Diffuser.h': [(
        'namespace chowdsp::Reverb\n{\n',
        'namespace chowdsp::Reverb\n{\n'
        '/** The numbers that the delays are drawn with. */\n'
        'inline std::minstd_rand& drawOfThisPedal()\n{\n'
        '    static thread_local std::minstd_rand draw;\n    return draw;\n}\n\n')],
    'chowdsp_Diffuser.cpp': [('std::random_device rd;', 'auto& rd = drawOfThisPedal();')],
    'chowdsp_FDN.cpp': [('std::random_device rd;', 'auto& rd = drawOfThisPedal();')],
    'SpringReverb.h': [('Random rand;', 'Random rand { 1 };')],
    # The level sets the delay, and one that was not a number read outside of the buffer.
    'SmoothReverb.cpp': [(
        'void SmoothReverb::prepare (double sampleRate, int samplesPerBlock)\n{\n',
        'void SmoothReverb::prepare (double sampleRate, int samplesPerBlock)\n{\n'
        '    chowdsp::Reverb::drawOfThisPedal().seed (1);\n'), (
        'ipow<2> (left[n] + right[n])',
        'ipow<2> (std::fmin (std::fmax (left[n] + right[n], -20.0f), 20.0f))')],
    'ShimmerReverb.cpp': [(
        'void ShimmerReverb::prepare (double sampleRate, int samplesPerBlock)\n{\n',
        'void ShimmerReverb::prepare (double sampleRate, int samplesPerBlock)\n{\n'
        '    chowdsp::Reverb::drawOfThisPedal().seed (2);\n')],
}

# What the window shows of a pedal is mostly private. PedalFace in src/Desk.cpp reads it.
FACE = re.compile(r'^( *)((?:virtual )?bool getCustomComponents \()', re.M)
START = re.compile(r'^bool \w+::getCustomComponents[^{;]*\{', re.M)
TOKEN = re.compile(r'''//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])'|[{}]''', re.S)


def strip(text, name):
    while True:
        start = START.search(text)
        if start is None:
            return text
        depth = 1
        for token in TOKEN.finditer(text, start.end()):
            depth += {'{': 1, '}': -1}.get(token.group(), 0)
            if depth == 0:
                break
        else:
            sys.exit('strip: no end of getCustomComponents in ' + name)
        text = (text[:start.start()] + text[start.start():start.end()].replace(
            'bool ', 'bool\t', 1) + ' return false; }' + text[token.end():])


def copy(source, path, out):
    with open(path, encoding='utf-8') as file:
        text = strip(file.read(), path)
    if path.endswith('.h'):
        text = FACE.sub(r'\1friend struct PedalFace;\n\1\2', text)
    for old, new in FIXES.get(os.path.basename(path), ()):
        if text.count(old) != 1:
            sys.exit('strip: upstream changed, look at FIXES for ' + path)
        text = text.replace(old, new)
    target = os.path.join(out, os.path.relpath(path, source))
    # Only what changed, so that make has less to do.
    if os.path.exists(target):
        with open(target, encoding='utf-8') as file:
            if file.read() == text:
                return
    os.makedirs(os.path.dirname(target), exist_ok=True)
    with open(target, 'w', encoding='utf-8') as file:
        file.write(text)


def main():
    upstream, out = sys.argv[1:]
    modules = os.path.join(upstream, 'modules/chowdsp_utils/modules/dsp')
    for place, _, files in os.walk(os.path.join(modules, 'chowdsp_reverb')):
        for name in files:
            copy(modules, os.path.join(place, name), out)
    source = os.path.join(upstream, 'src')
    copy(source, os.path.join(source, 'pch.h'), out)
    for folder in ('processors', 'state'):
        for place, _, files in os.walk(os.path.join(source, folder)):
            for name in files:
                if name not in LEFT_OUT and name.endswith(('.h', '.hpp', '.cpp')):
                    copy(source, os.path.join(place, name), out)


main()
