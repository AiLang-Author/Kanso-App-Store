# MediaWerks

MediaWerks is a native audio workstation frontend for [Ardour 9.11](https://ardour.org/) on [Kanso OS](https://github.com/AiLang-Author/Kanso-Operating-System).

The binary is `ardour-ui` (`/usr/bin/MediaWerks` once installed), and the application signature is `application/x-vnd.kanso-mediawerks`.

- Upstream: native Kanso window for the Ardour 9.11 engine, https://ardour.org/
- Licence: GNU GPL v2 only, file `COPYING`
- Store category: Multimedia-Audio; Deskbar section: Audio
- Status: works with gaps

## What it is

Kanso OS is a Linux-kernel-powered fork of Haiku OS. MediaWerks is built in the native BeAPI style: it uses Kanso's application, window, view, interface, and tracker kits directly. Those kits lead down to the OS interfaces and system calls without a GTK, Qt, or other GUI compatibility/adapter layer.

MediaWerks provides the native Kanso UI for Ardour. It includes arrange, mixer, inspector, transport, device/setup, and plug-in views. The Ardour engine remains on the Linux side of the system: the UI links Ardour's `libardour` and uses the Linux audio and host facilities supplied by Kanso, including ALSA/PipeWire audio paths and Linux plug-in hosts.

This is a GUI/engine integration, not a rewritten Ardour engine:

- **Native UI:** BeAPI application and controls, built specifically for Kanso.
- **DAW engine:** Ardour 9.11, built from `engine/` and linked through `libardour`.
- **Audio backend:** Linux audio facilities exposed by Kanso.
- **Plug-ins:** support for VST2, VST3, LV2, LADSPA, and CLAP where available.
- **No adapter GUI:** no GTK or Qt translation layer sits between MediaWerks and BeAPI.

## Building

```sh
export OUT=~/kanso-mediawerks-out
engine-build/build-deps.sh fetch    # download and check the library sources
engine-build/build-deps.sh          # build the libraries
engine-build/build-x11.sh           # the X11 stand-in plug-in windows use
engine-build/build-engine.sh        # build Ardour's engine
make ENGINE_OUT=$OUT                # build MediaWerks
./pack-kpac.sh                      # write the unsigned store package
```

It needs the Kanso GCC 13 toolchain (`~/kanso-br`) and a Kanso OS checkout (`KANSO_OS_DIR`).

## Where your files go

Everything you make is in one folder, `MediaWerks`, in your home folder:

| Folder | Holds |
| --- | --- |
| `Projects` | One folder per project, with its recordings and mixdowns |
| `Files` | Any other audio you want to use |
| `Samples` | Loops and one-shots. The Sounds tab lists these |
| `Stems` | Stem packs, and the raw stems you export: one folder per song |
| `MIDI` | MIDI files |
| `VST` | Plug-ins of any format |

The Files tab shows the open project's audio, then what is in these folders. `Projects` was named `Songs` before, and an old `Songs` folder is renamed at the next start. Kanso does not run programs from a home folder, so a plug-in in `VST` loads only where that is allowed. Plug-ins from the App Store always load.

## What is in `engine/`

Ardour 9.11.0 without its GTK GUI: no `gtk2_ardour`, bundled GTK (`libs/tk`), canvas, widgets or control-surface plug-ins, all of which link GTK. The first commit of the folder has the upstream files unchanged, so `git log -- engine` shows every Kanso edit. Two of those are ALSA fixes made on the PC.

Ardour is GNU GPL v2; the text is `engine/COPYING`.

This folder is the home of MediaWerks. It has everything from the former MediaWerks repository up to its `main` at `9945914`.

Video monitoring is not wired. Stock Ardour plays a picture in time with the transport through harvid. Cutting picture in a preview window is a later editor, not this package.

## License

GPL-2.0-only. See `COPYING`. This program links libardour.

## Build

The window and the engine are built from this folder with the Kanso GCC 13. `pack-kpac.sh` packs the result.

## Dependencies

`kanso_base >= 2026.4`. The engine is Ardour 9.11.

## Test

Start MediaWerks. The arrange window should open and the transport should be visible.

## What does not work

A test run has not been recorded. The engine tree still contains upstream notes and disabled blocks.

Upstream left unfinished notes, empty handlers, or switched-off blocks in these files: AAFClass.h, AAFCore.c, AAFCore.h, AAFIParser.c, AAFIface.c, AAFIface.h, AAFTypes.h, BBTTest.cc, CFunctions.h, ChangeDetectionFunction.cpp, ControlList.cc, ControlList.h, CurveTest.cc, Engine.cpp, Event.cc, LibCFB.c, LibCFB.h, Makefile, MidnamTest.cpp, Namespace.h, ProTools.c, RangeTest.cc, SMF.cc, SMF.h, SMFTest.cc, Sequence.cc, Sequence.h, TempoMapCutBufferTest.cc, TempoMapTest.cc, TimelineTest.cc, URIParser.c, a-comp.c, a-delay.c, a-exp.c, a-fluidsynth.cc, a-vapor.c, abstract_ui.inc.cc, alsa_audiobackend.cc, alsa_midi.cc, alsa_rawmidi.cc, alsa_slave.cc, analyser.cc, audio_buffer.cc, audio_port.cc, audio_region_read_test.cc, audio_track.cc, audio_unit.cc, audio_unit.h, audioengine.cc, audiofile_tagger.cc, audiofilesource.cc, audioregion.cc, audiosource.cc, auditioner.cc, automatable.cc, automation_control.cc, automation_list.cc, automation_watch.cc, auv2_scan.cc, base_ui.cc, basic_ui.cc, beats.h, broadcast_info.cc, buffer_set.cc, build-deps.sh, bundle.h, butler.cc, caimportable.cc, cartesian.cc, chan_count.cc, channel.cc, chunker_test.cc, circular_buffer.cc, combine_regions_test.cc, common.cc, control_math.h, control_protocol.cc, convert.cc, coreaudio_backend.cc, coreaudio_backend.h, coreaudio_pcmio.cc, coreaudio_pcmio.h, coreaudio_pcmio_aggregate.cc, coreaudiosource.cc, coreaudiosource.h, coremidi_io.cc, coremidi_io.h, delivery.cc, demo_noise.cc, devicelist.cc, disk_reader.cc, disk_writer.cc, dsp_load_calculator_test.cc, dummy_audiobackend.cc, encoder.c, exec_wrapper.c, export.cc, export_filename.cc, export_formats.h, export_graph_builder.cc, export_handler.cc, export_profile_manager.cc, ffmpegfileimportable.cc, ffmpegfilesource.h, file_archive.cc, fluid_chorus.c, fluid_defsfont.c, fluid_event.c, fluid_hash.c, fluid_iir_filter.c, fluid_midi.c, fluid_rvoice.c, fluid_rvoice_mixer.c, fluid_settings.c, fluid_sfont.c, fluid_synth.c, fluid_sys.c, fluid_voice.c, fluidsynth_priv.h, getopt_long.c, graphnode.cc, hid.c, import.cc, import_pt.cc, instrument_info.cc, internal_return.cc, internal_send.cc, io.cc, io_plug.cc, io_vector.h, ivstinterappaudio.h, ivstnoteexpression.h, jack_audiobackend.cc, jack_utils.cc, ladspa_plugin.cc, loadlib.c, location.cc, lstrlib.c, ltc_file_reader.cc, ltc_slave.cc, lua_api.cc, luabindings.cc, luaproc.cc, luasession.cc, lv2_plugin.cc, lxvst_plugin.cc, mac_vst_plugin.cc, mac_vst_support.cc, midi_buffer.cc, midi_clock_slave.cc, midi_clock_test.cc, midi_model.cc, midi_patch_manager.cc, midi_port.cc, midi_region.cc, midi_ring_buffer.cc, midi_source.cc, midi_state_tracker.cc, midi_stretch.cc, midi_surface.cc, midi_track.cc, midnam_patch.cc, minimp3.h, mmc.cc, monitor_return.cc, mountpoint.cc, mp3filesource.h, mtc_slave.cc, panner_1in2out.cc, panner_2in2out.cc, panner_balance.cc, panner_manager.cc, panner_shell.cc, parameter_descriptor.cc, parser.cc, pca.c, playback_buffer.h, playlist.cc, playlist_read_test.cc, plugin.cc, plugin.h, plugin_insert.cc, plugin_manager.cc, port.cc, port.h, port_engine.h, port_engine_shared.cc, port_manager.cc, portaudio_backend.cc, portaudio_io.cc, ptformat.cc, pulseaudio_backend.cc, rc_configuration.cc, rc_configuration.h, rcu.h, reallocpool.cc, region.cc, region.h, region_factory.cc, region_fx_plugin.cc, ringbuffer.h, route.cc, route.h, route_group.cc, rt_midibuffer.cc, rt_midibuffer.h, segment_descriptor.cc, sequence_property.h, session.cc, session.h, session_command.cc, session_configuration.cc, session_directory.cc, session_export.cc, session_ltc.cc, session_midi.cc, session_process.cc, session_state.cc, session_time.cc, session_transport.cc, session_vst.cc, silence_trimmer.h, silentfilesource.h, simple_export.cc, slavable_automation_control.cc, smf.c, smf_load.c, smf_save.c, smf_source.cc, smf_tempo.c, sndfileimportable.cc, sndfilesource.cc, solo_isolate_control.cc, source.cc, source_factory.cc, sr_converter.cc, srcfilesource.h, stack_allocator.h, stateful_diff_command.cc, step_sequencer.cc, stripable.h, surround_return.cc, surround_return.h, system_exec.cc, systemtest.cpp, tempo.cc, tempo.h, ticker.cc, timecode.c, timeline.cc, timeline.h, timer.cc, track.cc, track.h, transmitter.cc, transport_master.cc, triggerbox.cc, triggerbox.h, types.h, unknown_processor.cc, unknown_processor.h, uri_map.cc, utils.cc, value_as_string.h, vbap.cc, vbap_speakers.cc, vca.cc, vst2-scanner.cc, vst2_scan.cc, vst3-scanner.cc, vst3_host.cc, vst3_plugin.cc, vst3_scan.cc, vst_plugin.cc, vstwin.c, windows_vst_plugin.cc, winmmemidi_io.h, winmmemidi_output_device.cc, worker.cc, x11_host.c, zita-convolver.h.

## Notes

The Kanso window is GPL v2 only, the same licence as the Ardour engine it links.

The engine link line passes --disable-new-dtags so the library path is RPATH. The dependency build leaves these off, because the package does not ship the libraries' tests, examples, docs, or extra tools: BUILD_TESTING, BUILD_CXXLIBS, BUILD_PROGRAMS, BUILD_EXAMPLES, BUILD_DOCS, BUILD_BINDINGS, INSTALL_MANPAGES, OPUS_BUILD_TESTING, OPUS_BUILD_PROGRAMS, ENABLE_MPEG, LIBSAMPLERATE_EXAMPLES, LIBXML2_WITH_PYTHON, LIBXML2_WITH_LZMA, LIBXML2_WITH_PROGRAMS, LIBXML2_WITH_TESTS, ENABLE_TEST, ENABLE_CAT, ENABLE_CPIO, ENABLE_TAR, ENABLE_UNZIP, ENABLE_OPENSSL, ENABLE_LIBB2, ENABLE_LZMA, ENABLE_BZip2, ENABLE_LZ4, ENABLE_LIBXML2, ENABLE_EXPAT, ENABLE_PCREPOSIX, ENABLE_PCRE2POSIX, --disable-static, --disable-fortran, --disable-jack, --disable-avcodec, --disable-docs, --disable-tests, --disable-examples, --disable-tools, --disable-network-tests.
