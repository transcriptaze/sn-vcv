# TODO

## In Progress

- [x] DC blocking
- [x] Clamp input frequency
- [x] Better blurbs in plugin.json
- [x] Fix tags in plugin.json
- [x] Initialise module in sn-vco-channels
- [x] Invoke parent step() in sn-vc-channels
- [x] Phase parameter/input
    - [ ] Rather use lowercase phi symbol on front panel

- [x] SYNC in
    - [x] Hard sync
    - [x] Soft sync
    - [x] per channel sync

- [ ] SYNC out
    - [ ] sn-vco
    - [ ] sn-lfo
    - (?) per channel

- [ ] [Antialiasing](https://github.com/transcriptaze/sn-vcv/issues/3)
      - [x] Context menu
      - [x] sn-vco
      - [x] sn-vcox
      - [ ] Polyphase decimator
      - [ ] ALIASING.md

- [ ] Move sn_vco::dcblocking and sn_vc::antialias to  DCB and AA
- [ ] Default to AA filter depending on sampling rate

### sn-piano
- [x] rework for C++11
- [x] templatize FIFOs
- [x] StereoResampler
- [x] level
- [ ] CV2MIDI
    - [x] V/OCT
    - [x] gate
    - [x] velocity
    - [x] pedal
    - [x] channels
    - [x] latch notes in NOTE ON
    - https://github.com/VCVRack/Rack/blob/v2/src/core/CV_MIDI.cpp

- [ ] resample buffer
- [ ] SPEEX

- [ ] velocity_gamma (used by MIDI)
- [ ] reverb
- [ ] status LED widget (for e.g. catastrophic errors/reset)
- [ ] ENV variables (settings ??)
- [ ] presets
- [ ] fix/check command overflow reset and restart
- [ ] NB:
```
        // Setup/stopped engine only. A replacement is built in full before it is
        // installed; failure preserves the current bank. Voicing/options are fixed
        // for the Engine lifetime. To change them, construct a new Engine off audio.
```

### To Be Done

- (?) Set k-rate in ms
- [ ] Unit tests
- [ ] Dithering
- [ ] Phase modulation (all-pass filters, dispersion, etc)

## R & D

1. https://www.quantamagazine.org/mathematicians-identify-the-best-versions-of-iconic-shapes-20240105/#
2. https://www.quantamagazine.org/geometers-engineer-new-tools-to-wrangle-spacecraft-orbits-20240415/
3. https://www.quantamagazine.org/elliptic-curve-murmurations-found-with-ai-take-flight-20240305/
4. https://www.youtube.com/watch?v=fxzrpfezezE
5. https://www.youtube.com/watch?v=3depB4EZT7c
6. https://www.soundonsound.com/techniques/synthesizing-strings-string-machines


## Notes and References

1. https://github.com/qno/vcv-plugin-github-actions-example/blob/main/.github/workflows/build-plugin.yml
2. https://community.vcvrack.com/t/help-needed-for-beta-testing/20711/30
3. https://community.vcvrack.com/t/automated-building-and-releasing-plugins-on-github-with-github-actions/11364
4. https://community.vcvrack.com/t/rack-development-blog/5864/84
5. https://herbie.uwplse.org
6. `convert *.png -crop 392x331+281+90 cropped/screenshot%d.png`
7. https://github.com/nullJaX/vcvrack-patchable-devices
8. https://www.youtube.com/watch?v=yV52TMdGkng
9. https://surge-synthesizer.github.io/manual-xt/#string

10. https://community.vcvrack.com/t/anyone-has-done-profiling-on-a-module-code/7537/
11. https://wordsandbuttons.online/challenge_your_performance_intuition_with_cpp_sine.html
12. https://github.com/grafana/pyroscope
13. https://stackoverflow.com/questions/11445619/profiling-c-on-mac-os-x
14. https://stackoverflow.com/questions/3764978/why-hypot-function-is-so-slow
15. https://mattkretz.github.io/2019/01/18/optimizing-hypot-for-simd.html
