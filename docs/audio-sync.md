# Audio synchronization

Compute a bounded envelope from the represented entity's PCM (RMS or mean absolute amplitude; normalize sample format safely). Associate each level with a sample/frame range and stream generation. Map the playback cursor to the corresponding envelope, rather than animating at synthesis time. Use short windows and tune smoothing empirically.

Candidate AHI mechanisms: AHIET_CHANNELINFO / AHIEffChannelInfo for channel position, and AHIET_OUTPUTBUFFER for mixer output. The latter is unsuitable as a default source if unrelated sounds are mixed. Verify actual AROS implementation, driver support, callback context, units and timing before choosing. Mixer position is not necessarily audible device position.

Fallback: use the application's own playback buffer completion and monotonic timeline with documented latency bounds. Do not claim sample-accurate audible synchronization without evidence. Handle underrun, pause, cancellation, end, restart and stale events. Clear the display on cancellation; account separately for any residual hardware audio.

Keep the envelope producer separate from KITT so remote voices and other playback APIs can supply levels. The class neither opens audio devices nor owns audio buffers. Qualification: known PCM with silence and peaks, actual playback alignment, unrelated sound isolation and cancellation. No exhaustive driver matrix is required for the initial demonstrator.
