// render_017 (config/tu_split.csv tu 78, 0x42EC0-0x43020): not a translation unit.
//
// 0x42EC0 is not a function start. It is the middle of the loop of the function that begins in
// render_016's range (0x42BC0, the mesh-particle pool draw called three times from 0x17F9AB): the
// bytes before it (0x42E9D `subps xmm5,xmm3`, 0x42EBD `subps xmm1,xmm4`) run straight into it, it
// has no callers, and its "parameters" are that function's live registers and stack frame. The
// 0x42EC0 entry in config/function_starts_vtable_agent.csv is wrong; render_016 should extend to
// 0x43020.
