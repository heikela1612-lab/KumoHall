// End-to-end test of the real processor + editor (built with -DKUMO_BUILD_TESTS=ON).
// usage: KumoHallTest <outdir>    (needs a display, e.g. xvfb-run on Linux)
#include <juce_audio_processors/juce_audio_processors.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

static int failures = 0;
static void check (bool ok, const juce::String& what)
{
    std::printf ("[%s] %s\n", ok ? " OK " : "FAIL", what.toRawUTF8());
    if (! ok) ++failures;
}

static void click (juce::Component& c, juce::Point<float> pos)
{
    auto src = juce::Desktop::getInstance().getMainMouseSource();
    juce::MouseEvent e (src, pos, juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0,
                        &c, &c, juce::Time::getCurrentTime(), pos, juce::Time::getCurrentTime(), 1, false);
    c.mouseDown (e);
}

static void pump (int ms)
{
    juce::MessageManager::getInstance()->runDispatchLoopUntil (ms);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File outDir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());

    std::unique_ptr<juce::AudioProcessor> base (createPluginFilter());
    auto& proc = dynamic_cast<KumoHallProcessor&> (*base);
    const double fs = 48000.0;
    const int block = 512;
    proc.setPlayConfigDetails (2, 2, fs, block);
    proc.prepareToPlay (fs, block);

    juce::MidiBuffer midi;
    juce::Random rng (1);
    juce::AudioBuffer<float> buf (2, block), ref (2, block);

    auto fillNoise = [&] { for (int c = 0; c < 2; ++c) for (int i = 0; i < block; ++i) buf.setSample (c, i, rng.nextFloat() * 0.5f - 0.25f); ref.makeCopyOf (buf); };

    // 1) hall on: output = 0.9 * dry + wet, first samples (before pre-delay) are exactly 0.9 * dry
    fillNoise();
    proc.processBlock (buf, midi);
    float maxErr = 0.0f;
    for (int i = 0; i < 500; ++i)  // pre-delay is 21 ms ≈ 1000 samples
        maxErr = std::max (maxErr, std::abs (buf.getSample (0, i) - 0.9f * ref.getSample (0, i)));
    check (maxErr < 1.0e-6f, "first 500 samples = 90 % dry (err " + juce::String (maxErr) + ")");

    double eDry = 0, eWet = 0;
    for (int b = 0; b < 400; ++b)
    {
        fillNoise();
        proc.processBlock (buf, midi);
        if (b > 100)
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < block; ++i)
                {
                    const float w = buf.getSample (c, i) - 0.9f * ref.getSample (c, i);
                    eWet += w * w; eDry += ref.getSample (c, i) * ref.getSample (c, i);
                }
    }
    const double wetDb = 10.0 * std::log10 (eWet / eDry);
    std::printf ("       wet level relative to input (white noise): %.1f dB\n", wetDb);
    check (wetDb > -26.0 && wetDb < -16.0, "wet level is ~10 %");

    // 2) editor + click on the cloud -> bypass
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    ed->setVisible (true);
    pump (100);
    ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f)
        .rescaled (1280, 960, juce::Graphics::highResamplingQuality);
    juce::PNGImageFormat png;
    auto save = [&] (const char* name) {
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::FileOutputStream os (outDir.getChildFile (name));
        os.setPosition (0); os.truncate();
        png.writeImageToStream (img, os);
    };
    save ("editor_on.png");

    click (*ed, { 20.0f, 470.0f });  // landscape corner – not the cloud
    check (! proc.isBypassed(), "click on landscape does nothing");
    click (*ed, { 320.0f, 200.0f }); // middle of the cloud
    check (proc.isBypassed(), "click on cloud -> bypass");
    pump (1200);
    save ("editor_bypassed.png");

    // 3) bypassed: tail rings out, then output must be bit-identical to input
    int firstExactBlock = -1;
    for (int b = 0; b < 600; ++b)
    {
        fillNoise();
        proc.processBlock (buf, midi);
        bool exact = true;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < block; ++i)
                exact = exact && buf.getSample (c, i) == ref.getSample (c, i);
        if (exact && firstExactBlock < 0) firstExactBlock = b;
        if (! exact) firstExactBlock = -1;
    }
    check (firstExactBlock >= 0, "bypass is bit-exact after the tail (from "
                                     + juce::String (firstExactBlock * block / fs, 2) + " s)");

    // 4) click again -> hall back on
    click (*ed, { 320.0f, 200.0f });
    check (! proc.isBypassed(), "second click -> hall on again");
    pump (1200);

    // 5) state save / restore
    juce::MemoryBlock mb;
    proc.toggleBypass();
    proc.getStateInformation (mb);
    proc.toggleBypass();
    proc.setStateInformation (mb.getData(), (int) mb.getSize());
    check (proc.isBypassed(), "bypass state is saved with the project");

    ed.reset();
    std::printf ("%s\n", failures == 0 ? "ALL PASSED" : "FAILURES");
    return failures == 0 ? 0 : 1;
}
