# Recorded music

By default, the game plays its original AdLib music. These options replace it with recordings:

| Option          | Music                                                                  |
|-----------------|------------------------------------------------------------------------|
| `--music [DIR]` | [your own audio files](#music-from-your-own-files)                     |
| `--soloist`     | [Spotify](#music-from-spotify); against its terms, so at your own risk |
| `--metal`       | metal versions of the title song and the Apogee fanfare: from your own files with `--music`, or else from Spotify |

`--music` and `--soloist` cannot be combined. Songs without a recording stay AdLib music.

## Music from your own files

Bobby Prince, who composed the game's music, released new recordings of it in 2013. If you own them
as audio files, the game can play them instead of the AdLib music. No music comes with the game.

### Buying the songs

The iTunes Store sells all of them. This is Apple's shop for single songs and albums, not the Apple
Music subscription:

| What to buy                                                                                       | For       |
|---------------------------------------------------------------------------------------------------|-----------|
| [music from Major Stryker](https://music.apple.com/us/album/music-from-major-stryker/673259208), Bobby Prince (21 songs) | the game's songs |
| [Major Stryker Medley](https://music.apple.com/us/album/major-stryker-medley/932922548?i=932922561), Andrew Hulshult | `--metal`: title song |
| [Apogee Fanfare](https://music.apple.com/us/album/apogee-fanfare/1693533766?i=1693533770), Andrew Hulshult | `--metal`: logo |

You need an Apple Account, and a Windows PC or a Mac: Apple has no program for Linux. In December 2026
the album was $9.99 or €8.99, and the other two $0.99 or €0.99 each.

1. Open the Apple Music app. On older Windows installations, music is still in iTunes.
2. Show the store, if it is not in the sidebar. On Windows, that is *Sidebar Actions > Settings >
   General > Show > iTunes Store*; on a Mac, *Music > Settings > General > iTunes Store*.
3. Search for the title, and choose *iTunes Store* at the top right of the results.
4. Click the **price**, and sign in. Playing or adding a song with a subscription is not enough: those
   downloads are protected, and only Apple's own programs can play them.
5. Download the songs, if that does not happen by itself.
6. Find the files. On Windows, choose *Show in Explorer* in a song's *More* menu; they are normally
   under `Music\Apple Music` or `Music\iTunes\iTunes Media` in your user folder. On a Mac, select a
   song and choose *Song > Show in Finder*.

Apple explains this for [Windows](https://support.apple.com/en-us/118286) and
[Mac](https://support.apple.com/en-us/109337). Purchases are for
[personal, noncommercial use](https://www.apple.com/legal/internet-services/itunes/): do not share the
files, or include them with a copy of the game.

### Where to put the files

Copy them to this directory. The game makes it the first time you start it with `--music`:

| System  | Directory                          |
|---------|------------------------------------|
| Linux   | `~/.local/share/strykore/music/`   |
| Windows | `%APPDATA%\strykore\music\`        |

Then start the game with `--music`, or with `--music --metal`:

    build/strykore --data /path/to/major-stryker --music

For another directory, use `--music DIR`. With `--save DIR`, the standard one is `music` in there.

Keep the names the files came with. The game looks for the title at the end of the name, so
`01 Rock-it In Space.m4a` and `Bobby Prince - Rock-it In Space.mp3` both work, also in subdirectories.
It prints the titles it has no file for; those songs stay AdLib music. The Apogee fanfare is one of them
without `--metal`. "Takin' It Easy" is on the album, but not in the game.

On Linux, this needs the `ffmpeg` program, and plays M4A, MP3, FLAC, Ogg, Opus and WAV files. On
Windows, M4A, MP3, FLAC and WAV work without anything else; for the others, put `ffmpeg.exe` on the
`PATH`.

The music volume starts at 80% with these recordings, until you save a choice under Game Options.

## Music from Spotify

> [!IMPORTANT]
> **Using Spotify to create games is
> [against its developer policy](https://developer.spotify.com/personal/documentation/policy).** That
> policy says "Do not create a game, including trivia quizzes", and has no exception for background
> music. It also forbids overlapping Spotify's music with other audio, which the sound effects do.
> The game does show the cover art, details, logo and link that Spotify asks for.
>
> **Use this at your own risk.** Spotify may block your API key or act against your account. This
> project has no connection with Spotify and no permission from it. To stay within the rules, use
> [your own files](#music-from-your-own-files).

With `--soloist`, the game plays Bobby Prince's
[Major Stryker album](https://open.spotify.com/album/5ywL7dTpec7SIw5TR3gPqf) instead of the AdLib
music. It uses [Spotify Soloist](https://developer.spotify.com/personal/documentation/soloist),
Spotify's own player without a window.

`--metal` does the same, but plays Andrew Hulshult's
[Major Stryker Medley](https://open.spotify.com/track/0QxmKXjoezIXZTKWuRPZvI) on the title screen and
in the menus, and his [Apogee Fanfare](https://open.spotify.com/track/3QODss4pt4gXkNMN6GhGdZ) with the
logo. That fanfare is longer, so the logo stays until it has finished, or until you press a key.
"Rock It" in the jukebox is still the album's song.

### Cover art and song details

While Spotify plays, the game shows the song's cover, title, artists and album, as Spotify reports them:

* With at least 120 pixels beside the picture, as in full screen on a wide monitor, they stay to the
  right of it while the song plays.
* Otherwise they cover the top left corner of the picture for 6 seconds when a song starts.

Below them are Spotify's logo and a link, following its
[design guidelines](https://developer.spotify.com/documentation/design). Click anywhere on the cover,
details or logo to open the song on `open.spotify.com` in your browser. Move the mouse to see the
pointer. The game does not pause when you do this.

The setup script downloads the logo from Spotify; it does not come with the game. If you set up Soloist
before it did that, run the script once with `logo`. Without the file, the game shows the name as text.

The cover is downloaded with the `curl` program, which Windows 10 and later include. Without `curl`, or
if the download fails, only the text is shown.

### Setting it up

You need Spotify Premium, your own API key, and the Spotify app on the same network for pairing. Do not
share the key.

Linux:

    tools/soloist.sh setup
    build/strykore --data /path/to/major-stryker --soloist

Windows, in PowerShell, in the game's directory:

    powershell -ExecutionPolicy Bypass -File tools\soloist.ps1 setup
    .\strykore.exe --soloist

`setup` runs the first four of these, which also work one by one:

| Command    | What it does                                                                     |
|------------|----------------------------------------------------------------------------------|
| `download` | gets the newest Soloist from Spotify; repeat it when a build expires (90 days)   |
| `logo`     | gets Spotify's logo, to show with its songs                                      |
| `key`      | saves your own API key, made at <https://developer.spotify.com/dashboard/soloist> |
| `pair`     | waits until you select "Soloist" in the Spotify app's device list                |
| `status`   | shows the version, and whether Soloist runs and is logged in                     |

Everything goes in one directory outside the source tree: `~/.local/share/strykore/soloist/` or
`%APPDATA%\strykore\soloist\` (or `$STRYKORE_SOLOIST_DIR`). Its `data` directory holds the API key
and login, so keep it private. Delete the whole directory to undo the setup.

### How the Spotify music works

`src/sdl/soloist.c` starts Soloist when the game starts and stops it at exit. `StartMusic()`,
`StopAdLibPlayback()` and `StartAdLibPlayback()` in `src/music.c` tell `src/sdl/recordings.c` what to
play; a thread passes that on with `soloist ctl`. The AdLib player keeps running, but is left out of the
mix while Soloist plays. `src/sdl/nowplaying.c` downloads the cover and draws it with the song's details
on the window, not in the game's own video memory.

The AdLib music is used while Soloist starts up or is not logged in, and when a song does not start
within 3 seconds. The songs are matched by their titles in the game's jukebox. The Apogee fanfare is
not on the album, so the AdLib plays it, except with `--metal`.

### Limits of the Spotify music

* Songs start late, and may have a gap when they repeat.
* If playback stops halfway (connection lost, paused from another device), it stays silent until the
  next song.
* The music volume under Game Options sets Soloist's volume, also after a change in the Spotify app: the
  game sends it again with every song. It is 80% until you save a choice, which then also applies to the
  AdLib music without Soloist.
* If the game crashes, Soloist keeps running. The next game uses it, but does not stop it at exit.
* Messages go to the terminal, and Soloist's own to `soloist.log` in the directory above.
