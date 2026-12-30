// SPDX-License-Identifier: MIT
workspace "Synapse Shortcuts" "First-party C17 shortcut catalogue, conflict auditor, and opaque trusted-action dispatcher (0.2.0-alpha.4)." {

    !identifiers hierarchical

    model {
        user = person "Desktop User / Operator" "Queries keybindings from CLI or graphical guide, audits catalogue conflicts, and triggers trusted actions."
        packagers = person "Synapse Maintainer / Packager" "Updates defaults.tsv, compiles action registry, and validates conflict, locale, and MIT provenance gates."

        quickshell = softwareSystem "Quickshell Presentation Host" "Renders searchable keybinding guide and bare-Super active-window context menu; consumes versioned JSON and calls invoke with an opaque actionId." "External"
        hyprland = softwareSystem "Hyprland Compositor" "Owns physical key/release bindings and executes hyprctl Lua dispatches for window and workspace operations." "External"
        synapseWorkspaces = softwareSystem "synapse-workspaces" "First-party workspace topology CLI invoked via fixed argv for base desktop activation and parent/child navigation." "External"
        desktopTools = softwareSystem "Desktop Applications & Media Utilities" "Fixed-path binaries: foot, synapse-files, wpctl, brightnessctl, and playerctl." "External"
        coreLib = softwareSystem "libsynapse-core" "Released shared C17 runtime library providing bounded file I/O, trimming, fuzzy scoring, and JSON string escaping." "External"
        linuxProc = softwareSystem "Linux /proc & Package Filesystem" "Provides immutable /usr/share/synapse-shortcuts/defaults.tsv and /proc/<pid> metadata for same-UID Quickshell discovery." "External"

        synapseShortcuts = softwareSystem "synapse-shortcuts" "Authoritative C17 shortcut catalogue, normalized conflict auditor, and compile-time trusted-action dispatcher." {
            cliCore = container "CLI & Catalogue Core" "Parses CLI options, pins C/C.UTF-8 locale, loads and validates bounded TSV data, performs fuzzy search, detects duplicate normalized chords, and renders text or versioned JSON." "C17 (src/synapse_shortcuts.c)" {
                cliRouter = component "CLI Router & Locale Guard" "Pins LC_ALL=C and LC_CTYPE=C.UTF-8; parses list, audit, invoke, --version, and --help." "C17"
                catalogLoader = component "Bounded Catalogue Loader" "Reads up to 128 KiB / 128 records via libsynapse-core; enforces UTF-8, field limits, known categories/compatibility, and action registry membership." "C17"
                conflictAuditor = component "Chord Normalizer & Conflict Auditor" "Normalizes modifier order (SUPER/CTRL/SHIFT/ALT) and case; detects collisions and emits exit code 4 on audit." "C17"
                queryRenderer = component "Query Ranker & Contract Renderer" "Ranks entries via synapse_fuzzy_score and emits deterministic en_US text or synapse.shortcuts/v2, audit/v2, invoke/v1 JSON." "C17"
            }

            actionRegistry = container "Compile-Time Trusted Action Registry" "Maps 63 opaque actionId entries to fixed absolute argv command arrays, resolves single same-UID Quickshell PID, and spawns processes with stdout/stderr redirected to /dev/null." "C17 (src/actions.c, src/actions.h)" {
                idValidator = component "Action ID Registry & Validator" "Validates syntax (<=63 chars, [a-z0-9-.]) and looks up compile-time fixed argv definitions." "C17"
                qsPidResolver = component "Same-UID Quickshell PID Resolver" "Scans <=32,768 numeric /proc entries matching caller UID and allowlisted qs exe paths; fails closed unless count == 1." "C17"
                spawnDispatcher = component "Bounded posix_spawn Dispatcher" "Executes 1-2 fixed absolute argv commands with /dev/null stdio, 5 s wait timeout + SIGTERM, or detached launch." "C17"
            }

            defaultsCatalog = container "Immutable Shortcut Catalogue" "69 declarative tab-separated records (64 visible guide rows, 63 trusted action IDs) with no executable text." "TSV Data (data/defaults.tsv)"
        }

        # Context relationships
        user -> synapseShortcuts "Runs list, audit, and invoke via CLI" "POSIX CLI / argv"
        user -> quickshell "Searches guide and selects shortcut rows or bare-Super menu" "Wayland GUI"
        packagers -> synapseShortcuts "Audits defaults.tsv and runs distribution, locale, and hostile-fixture tests" "make test"
        quickshell -> synapseShortcuts "Fetches synapse.shortcuts/v2 JSON and invokes validated actionId" "Fixed argv / JSON stdout"
        synapseShortcuts -> coreLib "Uses bounded read, trim, fuzzy score, and JSON string escaping" "Dynamic link (libsynapse-core)"
        synapseShortcuts -> linuxProc "Reads defaults.tsv and inspects /proc/<pid> UID and exe symlink" "POSIX file / procfs"
        synapseShortcuts -> hyprland "Dispatches window/layout/scratchpad/resize actions" "/usr/bin/hyprctl dispatch"
        synapseShortcuts -> quickshell "Calls fixed synapse IPC methods using resolved PID" "/usr/bin/qs ipc --pid PID"
        synapseShortcuts -> synapseWorkspaces "Activates base desktops and navigates parent/child topology" "/usr/bin/synapse-workspaces"
        synapseShortcuts -> desktopTools "Launches terminal/files (detached) or adjusts audio/brightness/media" "posix_spawn fixed argv"

        # Container & component relationships
        synapseShortcuts.cliCore.cliRouter -> synapseShortcuts.cliCore.catalogLoader "Loads active catalogue"
        synapseShortcuts.cliCore.catalogLoader -> synapseShortcuts.defaultsCatalog "Reads immutable TSV records"
        synapseShortcuts.cliCore.catalogLoader -> coreLib "Calls synapse_read_file and synapse_trim"
        synapseShortcuts.cliCore.catalogLoader -> synapseShortcuts.actionRegistry.idValidator "Verifies every catalogue actionId exists"
        synapseShortcuts.cliCore.cliRouter -> synapseShortcuts.cliCore.conflictAuditor "Audits normalized chords on list and audit"
        synapseShortcuts.cliCore.cliRouter -> synapseShortcuts.cliCore.queryRenderer "Renders text or versioned JSON"
        synapseShortcuts.cliCore.queryRenderer -> coreLib "Calls synapse_fuzzy_score and synapse_json_string"
        synapseShortcuts.cliCore.cliRouter -> synapseShortcuts.actionRegistry.idValidator "Revalidates actionId on invoke"
        synapseShortcuts.actionRegistry.idValidator -> synapseShortcuts.actionRegistry.spawnDispatcher "Dispatches 1-2 compiled commands"
        synapseShortcuts.actionRegistry.spawnDispatcher -> synapseShortcuts.actionRegistry.qsPidResolver "Resolves @synapse-qs-pid@ token when invoking qs"
        synapseShortcuts.actionRegistry.qsPidResolver -> linuxProc "Scans /proc/<pid> stat UID and readlink exe"
        synapseShortcuts.actionRegistry.spawnDispatcher -> hyprland "Spawns /usr/bin/hyprctl"
        synapseShortcuts.actionRegistry.spawnDispatcher -> quickshell "Spawns /usr/bin/qs ipc --pid PID"
        synapseShortcuts.actionRegistry.spawnDispatcher -> synapseWorkspaces "Spawns /usr/bin/synapse-workspaces"
        synapseShortcuts.actionRegistry.spawnDispatcher -> desktopTools "Spawns /usr/bin/foot, wpctl, brightnessctl, playerctl"

        deploymentEnvironment "SynapseLinuxHost" {
            deploymentNode "Synapse Linux Workstation (x86-64 Baseline)" "Arch/Synapse Linux user session (Wayland or headless TTY)" "Linux" {
                deploymentNode "Package Filesystem (/usr)" "Immutable package-managed binaries and data" "FHS" {
                    containerInstance synapseShortcuts.cliCore
                    containerInstance synapseShortcuts.actionRegistry
                    containerInstance synapseShortcuts.defaultsCatalog
                    softwareSystemInstance coreLib
                }
                deploymentNode "User Wayland Session (Optional for CLI)" "Interactive graphical desktop session" "Hyprland + Quickshell" {
                    softwareSystemInstance quickshell
                    softwareSystemInstance hyprland
                    softwareSystemInstance synapseWorkspaces
                    softwareSystemInstance desktopTools
                }
                deploymentNode "Kernel Virtual Filesystem" "Runtime process metadata" "/proc" {
                    softwareSystemInstance linuxProc
                }
            }
        }
    }

    views {
        systemContext synapseShortcuts "SystemContext" "System context of synapse-shortcuts and its external boundaries." {
            include *
            autoLayout
        }

        container synapseShortcuts "Containers" "Container view of synapse-shortcuts." {
            include *
            autoLayout
        }

        component synapseShortcuts.cliCore "CliCoreComponents" "Internal components of the CLI & Catalogue Core." {
            include *
            autoLayout
        }

        dynamic synapseShortcuts "InvokeDispatchFlow" "Runtime flow for opaque actionId dispatch from Quickshell to target executables." {
            quickshell -> synapseShortcuts.cliCore "1. Runs synapse-shortcuts invoke ACTION_ID --format json"
            synapseShortcuts.cliCore -> synapseShortcuts.defaultsCatalog "2. Loads and validates immutable defaults.tsv"
            synapseShortcuts.cliCore -> synapseShortcuts.actionRegistry "3. Revalidates actionId against catalogue and compile-time registry"
            synapseShortcuts.actionRegistry -> linuxProc "4. Scans /proc (<=32,768 entries) for single same-UID Quickshell PID (for qs actions)"
            synapseShortcuts.actionRegistry -> hyprland "5. Spawns fixed absolute argv via posix_spawn (/dev/null stdio, 5 s bound)"
            synapseShortcuts.cliCore -> quickshell "6. Emits synapse.shortcuts.invoke/v1 JSON (exit 0) or fails closed (exit 1/2/3)"
            autoLayout
        }

        deployment synapseShortcuts "SynapseLinuxHost" "Deployment" "Single-host package deployment layout on Synapse Linux." {
            include *
            autoLayout
        }

        styles {
            element "Person" {
                background #0f4c81
                color #ffffff
                shape Person
            }
            element "Software System" {
                background #1f6fb2
                color #ffffff
            }
            element "External" {
                background #64748b
                color #ffffff
            }
            element "Container" {
                background #2563eb
                color #ffffff
            }
            element "Component" {
                background #3b82f6
                color #ffffff
            }
        }
    }
}
