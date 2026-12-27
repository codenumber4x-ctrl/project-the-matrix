# Security and privacy

Users may load projects and plugins from others, and hold private designs. Three rules
follow: opening a project must not run code, private data must not leave without a clear
choice, and a plugin must not be trusted only because it installs.

| Risk | Protection |
|---|---|
| Project file containing code | Projects are data. Custom equations and scripts are shown, and run only after the user trusts the project |
| Harmful or faulty plugin | Separate process, stated permissions, exact version recorded, signature for public ones |
| Damaged or hostile CAD or mesh file | Readers run in a separate process with limits, and are tested with random broken files |
| Changed download | Checksum and signature checked before installing |
| Private data in an export | Marked items are left out, and the list is shown first |
| Private data in a problem report | Nothing is sent automatically. The user sees and edits the report |
| Passwords | Never stored by us. SSH keys and the system's own store are used |
| Open network ports | Engine listens only on the same computer. Remote use goes through SSH, including ParaView, which has no login of its own |
| Shared cluster | Project files are readable only by the user, unless they choose otherwise |
| Known fault in a tool we ship | Release list of contents (SBOM) compared with public fault lists each week |

A separate process stops crashes and limits access, but is not a complete barrier against a
determined attacker. The plugin page says so.

The platform works without internet and has no usage tracking.

## Designs

```{spec} Trust before running code
:id: DES-SEC-001
:status: proposed
:links: REQ-OUT-004

A new project opens with its scripts, equations, and plugins switched off until trusted.
```

```{spec} Nothing leaves silently
:id: DES-SEC-002
:status: proposed
:links: REQ-OUT-002, REQ-OUT-004

No automatic reports or tracking. Exports list what is included and what was left out.
```
