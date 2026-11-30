#pragma once

#include <juce_core/juce_core.h>

// Runs yt-dlp + ffmpeg on a background thread. Owned by the plugin processor,
// so a conversion keeps going even if you close the plugin window in FL Studio.
class Converter : private juce::Thread
{
public:
    enum class State { idle, running, done, failed };

    struct Snapshot
    {
        State state = State::idle;
        juce::String message;
        juce::File result;   // last file that was converted successfully
    };

    Converter() : juce::Thread ("RiffGrab worker") {}
    ~Converter() override { stopThread (4000); }

    //==============================================================================
    // The installer puts yt-dlp and ffmpeg here (C:\ProgramData\RiffGrab\tools on Windows).
    static juce::File toolsDir()
    {
        return juce::File::getSpecialLocation (juce::File::commonApplicationDataDirectory)
                   .getChildFile ("RiffGrab")
                   .getChildFile ("tools");
    }

    // Older / manual location: %APPDATA%\RiffGrab\tools
    static juce::File userToolsDir()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("RiffGrab")
                   .getChildFile ("tools");
    }

    static bool looksLikeYouTubeUrl (const juce::String& text)
    {
        const auto t = text.trim();

        if (! (t.startsWithIgnoreCase ("https://") || t.startsWithIgnoreCase ("http://")))
            return false;

        const auto host = t.fromFirstOccurrenceOf ("://", false, false)
                           .upToFirstOccurrenceOf ("/", false, false)
                           .toLowerCase();

        return host == "youtu.be" || host == "youtube.com" || host.endsWith (".youtube.com");
    }

    Snapshot getSnapshot() const
    {
        const juce::ScopedLock sl (lock);
        return snap;
    }

    //==============================================================================
    void convert (const juce::String& url, const juce::String& format, const juce::File& outDir)
    {
        if (isThreadRunning())
            return;

        job.type   = Job::convert;
        job.url    = url.trim();
        job.format = (format == "mp3") ? "mp3" : "wav";
        job.outDir = outDir;

        set (State::running, "Downloading and converting...");
        startThread();
    }

    void updateTool()
    {
        if (isThreadRunning())
            return;

        job.type = Job::update;
        set (State::running, "Updating yt-dlp...");
        startThread();
    }

private:
    struct Job
    {
        enum Type { convert, update } type = convert;
        juce::String url, format;
        juce::File outDir;
    };

    //==============================================================================
    static juce::String exeName (const juce::String& name)
    {
       #if JUCE_WINDOWS
        return name + ".exe";
       #else
        return name;
       #endif
    }

    // On Windows, JUCE joins the arguments with spaces, so paths need quotes.
    static juce::String quoteArg (const juce::String& s)
    {
       #if JUCE_WINDOWS
        return s.quoted();
       #else
        return s;
       #endif
    }

    // Looks in the installer's tools folder first, then %APPDATA%\RiffGrab\tools, then your PATH.
    static juce::File findTool (const juce::String& name)
    {
        const auto file = exeName (name);

        for (const auto& dir : { toolsDir(), userToolsDir() })
        {
            const auto local = dir.getChildFile (file);

            if (local.existsAsFile())
                return local;
        }

        juce::StringArray dirs;
       #if JUCE_WINDOWS
        dirs.addTokens (juce::SystemStats::getEnvironmentVariable ("PATH", {}), ";", "\"");
       #else
        dirs.addTokens (juce::SystemStats::getEnvironmentVariable ("PATH", {}), ":", "\"");
       #endif

        for (auto& d : dirs)
        {
            const auto f = juce::File (d).getChildFile (file);
            if (f.existsAsFile())
                return f;
        }

        return {};
    }

    void set (State s, const juce::String& message, const juce::File& f = {})
    {
        const juce::ScopedLock sl (lock);
        snap.state = s;
        snap.message = message;

        if (f != juce::File())
            snap.result = f;
    }

    void fail (const juce::String& message) { set (State::failed, message); }

    //==============================================================================
    void run() override
    {
        if (job.type == Job::update)
            runUpdate();
        else
            runConvert();
    }

    bool runProcess (const juce::StringArray& args, juce::String& text, int& exitCode)
    {
        juce::ChildProcess proc;

        if (! proc.start (args, juce::ChildProcess::wantStdOut | juce::ChildProcess::wantStdErr))
        {
            fail ("Couldn't start " + args[0].unquoted() + ". Check that the file isn't blocked by antivirus.");
            return false;
        }

        juce::MemoryBlock data;
        char buffer[2048];

        for (;;)
        {
            const auto n = proc.readProcessOutput (buffer, (int) sizeof (buffer));

            if (n > 0)
                data.append (buffer, (size_t) n);
            else if (! proc.isRunning())
                break;
            else
                juce::Thread::sleep (30);

            if (threadShouldExit())
            {
                proc.kill();
                fail ("Cancelled.");
                return false;
            }
        }

        exitCode = (int) proc.getExitCode();
        text = juce::String::fromUTF8 ((const char*) data.getData(), (int) data.getSize());
        return true;
    }

    static juce::File newestFile (const juce::File& dir, const juce::String& extension, juce::Time since)
    {
        juce::File best;
        juce::Time bestTime;

        for (auto& f : dir.findChildFiles (juce::File::findFiles, false, "*." + extension))
        {
            const auto t = f.getLastModificationTime();

            if (t >= since && (best == juce::File() || t > bestTime))
            {
                best = f;
                bestTime = t;
            }
        }

        return best;
    }

    void runConvert()
    {
        if (! looksLikeYouTubeUrl (job.url))
        {
            fail ("That isn't a YouTube link. Copy the link from your browser's address bar or YouTube's Share button, then paste it again.");
            return;
        }

        const auto ytdlp  = findTool ("yt-dlp");
        const auto ffmpeg = findTool ("ffmpeg");

        if (! ytdlp.existsAsFile())
        {
            fail ("yt-dlp is missing. Put " + exeName ("yt-dlp") + " in " + toolsDir().getFullPathName());
            return;
        }

        if (! ffmpeg.existsAsFile())
        {
            fail ("ffmpeg is missing. Put " + exeName ("ffmpeg") + " in " + toolsDir().getFullPathName());
            return;
        }

        if (! job.outDir.createDirectory().wasOk())
        {
            fail ("Couldn't create the output folder. Use Change folder to pick another one.");
            return;
        }

        const auto started = juce::Time::getCurrentTime();
        const auto outTemplate = job.outDir.getFullPathName() + juce::File::getSeparatorString()
                                   + "%(title).120B.%(ext)s";

        juce::StringArray args;
        args.add (quoteArg (ytdlp.getFullPathName()));
        args.add ("--no-playlist");
        args.add ("--no-mtime");
        args.add ("--no-warnings");
        args.add ("-x");
        args.add ("--audio-format");
        args.add (job.format);
        args.add ("--audio-quality");
        args.add ("0");
        args.add ("--ffmpeg-location");
        args.add (quoteArg (ffmpeg.getFullPathName()));
        args.add ("-o");
        args.add (quoteArg (outTemplate));
        args.add ("--print");
        args.add ("after_move:filepath");
        args.add ("--");      // everything after this is treated as a URL, never as an option
        args.add (job.url);

        juce::String output;
        int exitCode = -1;

        if (! runProcess (args, output, exitCode))
            return;

        // yt-dlp prints the final file path on its last line.
        juce::File result;
        const auto lines = juce::StringArray::fromLines (output);

        for (int i = lines.size(); --i >= 0;)
        {
            const auto line = lines[i].trim();

            if (line.isNotEmpty() && juce::File::isAbsolutePath (line) && juce::File (line).existsAsFile())
            {
                result = juce::File (line);
                break;
            }
        }

        // Fallback if the printed path got mangled (non-ASCII characters in the title).
        if (! result.existsAsFile())
            result = newestFile (job.outDir, job.format, started);

        if (result.existsAsFile())
        {
            set (State::done, "Done. Drag the file below into your project.", result);
            return;
        }

        juce::String reason = "Conversion failed (code " + juce::String (exitCode) + ").";

        for (int i = lines.size(); --i >= 0;)
        {
            if (lines[i].trim().startsWithIgnoreCase ("ERROR"))
            {
                reason = lines[i].trim().substring (0, 170);
                break;
            }
        }

        fail (reason + " If this keeps happening, tap Update yt-dlp.");
    }

    void runUpdate()
    {
        const auto ytdlp = findTool ("yt-dlp");

        if (! ytdlp.existsAsFile())
        {
            fail ("yt-dlp is missing. Put " + exeName ("yt-dlp") + " in " + toolsDir().getFullPathName());
            return;
        }

        juce::String output;
        int exitCode = -1;

        if (! runProcess ({ quoteArg (ytdlp.getFullPathName()), "-U" }, output, exitCode))
            return;

        auto lines = juce::StringArray::fromLines (output);
        lines.removeEmptyStrings (true);

        const auto text = lines.isEmpty() ? juce::String ("yt-dlp is up to date.")
                                          : lines[lines.size() - 1].trim();

        if (exitCode == 0)
            set (State::done, text);
        else
            fail (text);
    }

    //==============================================================================
    mutable juce::CriticalSection lock;
    Snapshot snap;
    Job job;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Converter)
};
