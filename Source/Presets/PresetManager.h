#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// Presets de fabrica (puntos de partida orientativos) y de usuario (XML).
class PresetManager
{
public:
    // nombre, meta LUFS, tolerancia, limite TP, referencia de 4 bandas (dB respecto al total)
    struct Factory { const char* name; float v[7]; };
    static const std::array<Factory, 10>& factory()
    {
        static const std::array<Factory, 10> f {{
            { "Predeterminado",          { -14,  1.0f, -1.0f, -5, -3, -9,  -15 } },
            { "Mastering Urbano",        { -9,   1.0f, -1.0f, -3, -4, -11, -17 } },
            { "Mastering Champeta",      { -9,   1.0f, -1.0f, -4, -3, -10, -15 } },
            { "Mastering Afrobeat",      { -9.5f,1.0f, -1.0f, -3, -4, -11, -16 } },
            { "Mastering Dancehall",     { -9,   1.0f, -1.0f, -3, -4, -11, -17 } },
            { "Mastering Reggaeton",     { -8,   1.0f, -1.0f, -3, -4, -11, -17 } },
            { "Mastering R&B",           { -11,  1.0f, -1.0f, -4, -3, -11, -18 } },
            { "Mastering Pop",           { -10,  1.0f, -1.0f, -6, -3, -8,  -14 } },
            { "Mastering Electronica",   { -8,   1.0f, -1.0f, -3, -5, -9,  -14 } },
            { "Mastering Instrumental",  { -14,  1.5f, -1.0f, -6, -3, -9,  -15 } } }};
        return f;
    }
    static const juce::StringArray& ids()
    {
        static const juce::StringArray s { "target", "tolerance", "tplimit", "refLow", "refMid", "refHigh", "refAir" };
        return s;
    }

    explicit PresetManager (juce::AudioProcessorValueTreeState& s) : state (s) {}

    static juce::File folder()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                 .getChildFile ("The Manager Factory/Studio Master/Presets");
    }
    juce::StringArray names() const
    {
        juce::StringArray n;
        for (auto& f : factory()) n.add (f.name);
        juce::StringArray user;
        for (auto& f : folder().findChildFiles (juce::File::findFiles, false, "*.xml")) user.add (f.getFileNameWithoutExtension());
        user.sortNatural();
        n.addArray (user);
        return n;
    }
    juce::String current() const { return state.state.getProperty ("preset", "Predeterminado").toString(); }
    static bool isFactory (const juce::String& name)
    {
        for (auto& f : factory()) if (name.equalsIgnoreCase (f.name)) return true;
        return false;
    }
    void set (const juce::String& id, float value)
    {
        if (auto* p = state.getParameter (id))
        {
            p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (value)); p->endChangeGesture();
        }
    }
    float get (const juce::String& id) const { return state.getRawParameterValue (id)->load(); }

    void load (const juce::String& name)
    {
        bool found = false;
        for (auto& f : factory())
            if (name == f.name) { for (int i = 0; i < 7; ++i) set (ids()[i], f.v[i]); found = true; }
        if (! found)
            if (auto xml = juce::XmlDocument::parse (folder().getChildFile (name + ".xml")))
            {
                for (auto& id : ids()) if (xml->hasAttribute (id)) set (id, (float) xml->getDoubleAttribute (id));
                found = true;
            }
        if (found) state.state.setProperty ("preset", name, nullptr);
    }
    bool save (const juce::String& raw)
    {
        const auto name = juce::File::createLegalFileName (raw.trim());
        if (name.isEmpty() || isFactory (name) || ! folder().createDirectory()) return false;
        juce::XmlElement xml ("PRESET");
        for (auto& id : ids()) xml.setAttribute (id, (double) get (id));
        if (! xml.writeTo (folder().getChildFile (name + ".xml"))) return false;
        state.state.setProperty ("preset", name, nullptr);
        return true;
    }
    void remove (const juce::String& name)
    {
        if (isFactory (name)) return;
        folder().getChildFile (name + ".xml").deleteFile();
        load ("Predeterminado");
    }
private:
    juce::AudioProcessorValueTreeState& state;
};
