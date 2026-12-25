# LOCKED: Widevine in Iceweasel. Do not touch.

`patches/iceweasel_esr-153.5.1.patchset`, widget components.conf: the
nsAppShell entry must keep
`ALLOW_IN_GPU_RDD_VR_SOCKET_UTILITY_AND_GMPLUGIN_PROCESS`. Without GMPLUGIN
every plugin process exits at start, and Widevine and ClearKey both fail.
Confirmed working on the real PC with 153.5.8 on 2026-12-25.

Do not edit, revert or drop it without the owner's written OK. This applies
to people and to agents (Grok, Claude). The 161.0 patchset has its own
version of this line. Keep GMPLUGIN there too.

The full notes and the noexec patch are in the Kanso OS repo:
`src/kanso/apps/iceweasel/WIDEVINE_LOCKED.md`.
