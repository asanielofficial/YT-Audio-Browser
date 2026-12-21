#pragma once

#include "clip.h"
#include "pathstr.h"

#include <atomic>
#include <functional>
#include <string>
#include <vector>

namespace ytb {

struct Hit {
   std::string site;
   std::string id;
   std::string title;
   std::string uploader;
   std::string url;
   int durationSec = 0;
};

struct Tools {
   PathStr dir;       // folder the tools were found in
   PathStr ytdlp;     // full path to yt-dlp
   PathStr ffmpegDir; // folder holding ffmpeg (empty if not found)
   PathStr deno;      // full path to deno (empty if not found)
};

// Finds yt-dlp (see the platform's ytdlp source for the search order).
// On failure `why` explains where to put it.
bool locateTools(Tools &out, PathStr &why);

// Where downloads go: settings.ini [Paths] DownloadDir if set, else the Music folder
// (Music\YtAudioBrowser). Created on demand.
PathStr downloadDir();

// Runs one yt-dlp search (or lists a pasted URL). `target` is either
// "ytsearch8:query" or a URL. At most `maxResults` hits are listed.
// Returns the yt-dlp exit code (-2 if cancelled).
int searchOne(const Tools &t, const std::string &siteLabel, const std::string &target,
              int maxResults, const std::atomic<bool> &cancel, const std::function<void(Hit &&)> &onHit,
              std::string &lastError);

// Downloads `url` as audio in `format` (wav, flac, mp3, m4a, opus), or just the
// section given by `clip`.
// `outPath` receives the final file path on success.
int downloadAudio(const Tools &t, const std::string &url, const PathStr &format,
                  const ClipSpec &clip, const std::atomic<bool> &cancel,
                  const std::function<void(double)> &onProgress, PathStr &outPath,
                  std::string &lastError);

// Scratch folder for previews (cache; created on demand).
PathStr previewDir();

// Fetches `seconds` of audio starting at `startSec` at low quality and converts it to a stereo WAV at
// `sampleRate`, for auditioning. `outPath` receives the WAV; the caller deletes it.
int previewAudio(const Tools &t, const std::string &url, double startSec, int seconds, int sampleRate,
                 const std::atomic<bool> &cancel, PathStr &outPath, std::string &lastError);

// yt-dlp -U, streaming its output.
int updateYtDlp(const Tools &t, const std::atomic<bool> &cancel,
                const std::function<void(const std::string &)> &onLine);

} // namespace ytb
