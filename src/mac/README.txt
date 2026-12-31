WOODSHED FOR MAC 0.17

START
1. Drag Woodshed into your Applications folder, then open it.
2. The first time, your Mac says it can't check the app, because it isn't from the App Store. Click Done.
   Then open System Settings > Privacy & Security, scroll down, and click Open Anyway next to Woodshed. You only do this once per version.
   (On macOS 14 or older you can also right-click Woodshed and choose Open.)
3. Plug in your audio interface, and turn your speakers or headphones down.
4. Press the power button at the bottom left. Your Mac asks to let Woodshed use the microphone: that's how it hears your guitar, so choose Allow.
It needs macOS 11.3 or newer, on Apple silicon or an Intel Mac from about 2014 on. You need to be online to open it.

SOUND
- Choose the interface and input under Rig > Audio interface. One interface for both guitar and sound works best.
  You can also play in through one device and listen on another ("... in, ... out").
- Start at 128 samples. Try 64, then 32. If you hear clicks, go back up one step.
- Turn off Direct monitoring on the interface, or you'll hear dry guitar on top of the amp.
- With no interface plugged in, the drums still play through your speakers.
- Bluetooth headphones are too late to play guitar through. Use a cable.

LOGIC PRO AND GARAGEBAND
- In Woodshed, open the Woodshed menu at the top left of the screen and choose Add Plug-ins to Logic Pro. That adds two: Woodshed Rig for guitar and Woodshed Vocal for voices. Then quit and reopen Logic.
- On a guitar track, click an empty Audio FX slot > Audio Units > Woodshed > Woodshed Rig.
- You get the pedalboard, amp, cab, delay and tuner. Settings are saved with the song, and the knobs can be automated.
- Drums, the looper, clips and recording stay in the app. Presets you saved in the app show up in the plugin; to save new ones there, use Logic's own preset menu.
- Turn on the track's Input Monitoring to hear yourself, and set Logic's I/O buffer to 128 or lower.
- Close Woodshed or turn its rig off while you use the plugin, or you'll hear your guitar twice.
- When you update Woodshed, open it once and it updates the plug-ins too.

NEW IN 0.17
- Band: the chord changes sit beside the Play button, on every Band tab. The bar you're in fills up as it plays, and the next one is outlined. Pick the key and the progression right there, or click a chord for its fingerings.
- Drums moved inside Band. The Drums tab opens there, with the Play button, tempo and chords still on top. Drums only plays just the drums.
- Click the tempo in Band to type one.
- Shortcuts: Band is Command+4, Tools Command+5, Rig Command+6, Vocal Command+7, Notepad Command+8, Settings Command+9.

NEW IN 0.16
- Band: a new screen with drums, bass, keys and guitar. Pick who's playing, press Play, and change anything while it runs. There are 22 ready-made styles, and you can save your own.
- Each player has a sound, a part, a feel, fills and tone. Keys: grand, upright, Rhodes, Wurlitzer, 80s electric grand, organ and soft pad. Bass: fingered, round, bright jazz, upright and synth. Guitar: acoustic, clean, hollow body and crunch.
- A style also sets the groove and kit under Drums. The bass follows the kick, including a feel or swing you've changed there.
- Changes is now Band > Chords, where you also record a loop. Bass and drums can play along with your loop.

NEW IN 0.15
- Piano: in Tools > Changes, set Sound to Piano or Piano + pad. It starts on held chords, so there's room to play over it. There are six new progressions too, and a chord volume.
- Drums, Chords and Click buttons at the top of the tools play together in any mix, from any tool, on one tempo. Anything you add comes in on the next bar.
- Changes now follows the drums' time signature, so 3/4 and 7/8 line up on the bar. Chords and clicks swing with shuffle grooves.
- Fills can follow the chords (Drums > Fill every > With the chords): a 12-bar blues gets its fill in bar 12.
- Guitar chords used to land about 50 ms late. Now they're on the beat.
- A loop you record in Changes stays with the drums, and can be recorded over them.
- Match drums is gone: the tools and drums always share a tempo. Line up by ear is still there while the drums play.
- New logo.

NEW IN 0.14.1
- The amp's power switch now works like a real one: off is silent. It used to send your bare guitar through the cab. For pedals straight into the cab, choose No amp in the amp list.
- Clean has more body and less glare, and is about as loud as the other amps.
- 0.14.2 fixes the amp's power light and glow. After a click they showed the opposite of what the amp was doing. The cab had the same problem.

MOON REEL (new in 0.14, in the app and in Woodshed Rig)
- A tape echo pedal with three playback heads and a built-in spring reverb. Pick heads and reverb on its label. Rate sets the echo time (head 1, 69 to 177 ms; heads 2 and 3 land later), and turning it bends the pitch like real tape. Past about 8.5, Repeats starts to build on itself, so mind the volume. Tape age makes the echoes darker, wobblier and rougher.
  It's our own model, built from the published figures of the Roland RE-201 Space Echo and not measured from a real one. Roland has nothing to do with this app.

VOCAL (new in 0.13: Command+7)
- Sing or talk through a tube preamp, opto compressor and four-band EQ, alongside the guitar rig, drums and looper.
- Turn mic on, and pick the input it's plugged into. With two inputs, keep the guitar in one and the mic in the other. With one, the guitar rig goes quiet while the mic is on.
- Use headphones: a live mic near speakers howls. For the same reason the mic is always off when you open Woodshed.
- Turn off Direct monitoring on the interface. Condenser mics need its 48V button on.
- Record saves your voice in the mix. The looper only loops the guitar.
- The controls work as described under Woodshed Vocal below; it's the same strip.

WOODSHED VOCAL (new in 0.13, for Logic Pro and GarageBand)
- A tube preamp, opto compressor and four-band EQ in one strip, for voices, bass and acoustic guitar. In Logic: Audio FX > Audio Units > Woodshed > Woodshed Vocal.
- Start with one of the Starting points, then set Gain so the meter sits around 0 on loud words. Switch the meter to Squeeze and turn Threshold down until it reads 3 to 6 dB.
- Input changes the color: Line is cleanest, Mic adds a transformer that thickens deep notes, Instrument is for bass and guitar and sounds like Line.
- Mids to sidechain turns the two mid bands into the compressor's steering wheel. "Tame the S's" is set up that way.
- Drag a knob up or down (hold Shift for fine moves), double-click to reset it, or click its value and type.
- It's our own model, built from the published figures of the Avalon VT-737sp and not measured from a real one. Avalon has nothing to do with this app.
- It adds under a millisecond of delay, which Logic lines up by itself.

DRUMS AND TOOLS TOGETHER (new in 0.12)
- Metronome, Scales and the Band share one tempo with the drums. Change it in either place and the other follows.
- Start a tool while the drums play and it waits for the next bar, then stays locked to them. It works the other way too: drums started under a running tool come in on its next bar.
- Play scale now follows the tempo, in the note value closest to its old speed. The metronome's beats per bar follow the drums as well.
- If a tool sounds a touch early or late (Bluetooth, or two different outputs), use Line up by ear.

SHORTCUTS (also in the Play menu)
- Command+1 to 9 screens. Option+1 to 9, and 0 for the tenth, step on that pedal; add Shift for its second switch
- Command+D drums, Shift+Command+D fill. Command+L loop, Command+. stop it, Shift+Command+L undo a layer
- Command+T tuner, Shift+Command+R record, Command+E rotary slow or fast, Control+Command+F full screen
- With a clip open: Space play, arrows move and change speed, A / B / L loop

FILES
- Recordings go to Music/Woodshed. Settings are in your Library folder, under Application Support/Woodshed.
- This app keeps its own clips and progress. To bring yours over: Settings > Export backup in the browser, then Import backup here.

LICENSE
Free software under the GNU GPL v3. Source code: https://github.com/gardinermatthew/woodshed-desktop
Credits for the amps, cabs and drums are inside the app (right-click > Show Package Contents > Contents/Resources/licenses).
