#include "Library.h"
#include "ArData.h"
#include <map>

namespace ar
{
const Library& Library::get()
{
    static Library lib;
    return lib;
}

Library::Library()
{
    loadSounds();
    loadStyles();
}

static juce::var parseResource (const char* name)
{
    int size = 0;
    const char* data = ArData::getNamedResource (name, size);
    jassert (data != nullptr);
    if (data == nullptr)
        return {};
    return juce::JSON::parse (juce::String::fromUTF8 (data, size));
}

static const char* findByFilename (const juce::String& filename, int& size)
{
    for (int i = 0; i < ArData::namedResourceListSize; ++i)
        if (filename == ArData::originalFilenames[i])
            return ArData::getNamedResource (ArData::namedResourceList[i], size);
    size = 0;
    return nullptr;
}

void Library::loadSounds()
{
    juce::FlacAudioFormat flac;
    const auto manifest = parseResource ("sounds_json");
    auto* obj = manifest.getDynamicObject();
    if (obj == nullptr)
        return;
    for (auto& prop : obj->getProperties())
    {
        Sound s;
        s.name = prop.name.toString();
        if (auto* layers = prop.value.getArray())
        {
            for (auto& layer : *layers)
            {
                std::vector<juce::AudioBuffer<float>> rr;
                if (auto* files = layer.getArray())
                {
                    for (auto& f : *files)
                    {
                        int size = 0;
                        const char* data = findByFilename (f.toString(), size);
                        if (data == nullptr)
                            continue;
                        std::unique_ptr<juce::AudioFormatReader> reader (
                            flac.createReaderFor (new juce::MemoryInputStream (data, (size_t) size, false), true));
                        if (reader == nullptr)
                            continue;
                        juce::AudioBuffer<float> buf (1, (int) reader->lengthInSamples + 4);
                        buf.clear();
                        reader->read (&buf, 0, (int) reader->lengthInSamples, 0, true, false);
                        rr.push_back (std::move (buf));
                    }
                }
                if (! rr.empty())
                    s.layers.push_back (std::move (rr));
            }
        }
        sounds.push_back (std::move (s));
    }
}

void Library::loadStyles()
{
    const auto data = parseResource ("styles_json");
    ppq = (int) data.getProperty ("ppq", 96);
    std::map<juce::String, int> soundIndex;
    for (int i = 0; i < (int) sounds.size(); ++i)
        soundIndex[sounds[(size_t) i].name] = i;

    if (auto* ks = data.getProperty ("kits", {}).getArray())
    {
        for (auto& k : *ks)
        {
            Kit kit;
            kit.name = k.getProperty ("name", {}).toString();
            kit.description = k.getProperty ("desc", {}).toString();
            if (auto* pads = k.getProperty ("pads", {}).getArray())
                for (auto& p : *pads)
                {
                    PadDef d;
                    d.role = p.getProperty ("role", {}).toString();
                    d.name = p.getProperty ("name", {}).toString();
                    auto it = soundIndex.find (p.getProperty ("sound", {}).toString());
                    d.sound = it != soundIndex.end() ? it->second : -1;
                    kit.pads.push_back (d);
                }
            kits.push_back (std::move (kit));
        }
    }
    if (auto* ss = data.getProperty ("styles", {}).getArray())
    {
        for (auto& s : *ss)
        {
            Style st;
            st.kit = (int) s.getProperty ("kit", 0);
            st.name = s.getProperty ("name", {}).toString();
            st.bpm = (double) s.getProperty ("bpm", 100.0);
            st.num = (int) s.getProperty ("num", 4);
            st.den = (int) s.getProperty ("den", 4);
            if (auto* ps = s.getProperty ("patterns", {}).getArray())
                for (auto& p : *ps)
                {
                    Pattern pat;
                    pat.name = p.getProperty ("name", {}).toString();
                    pat.lengthTicks = (int) p.getProperty ("len", 0);
                    if (auto* ev = p.getProperty ("ev", {}).getArray())
                        for (int i = 0; i + 2 < ev->size(); i += 3)
                            pat.notes.push_back ({ (int) (*ev)[i], (int) (*ev)[i + 1], (int) (*ev)[i + 2] });
                    std::stable_sort (pat.notes.begin(), pat.notes.end(), [] (const Note& a, const Note& b) { return a.tick < b.tick; });
                    st.patterns.push_back (std::move (pat));
                }
            styles.push_back (std::move (st));
        }
    }
}

std::vector<int> Library::stylesOfKit (int kit) const
{
    std::vector<int> out;
    for (int i = 0; i < (int) styles.size(); ++i)
        if (styles[(size_t) i].kit == kit)
            out.push_back (i);
    return out;
}

int Library::totalPatterns() const
{
    int n = 0;
    for (auto& s : styles)
        n += (int) s.patterns.size();
    return n;
}
} // namespace ar
