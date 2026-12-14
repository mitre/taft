# TAFT documentation

**TAFT** (Test Automation Framework for TOAC) is a C++ framework for running configured aircraft-dynamics scenarios and writing CSV results for research and test automation.
It uses the public [aircraft_simulation_core](https://github.com/mitre/aircraft_simulation_core) library for aircraft models and simulation infrastructure.

- [TAFT documentation](#taft-documentation)
  - [Introduction](#introduction)
    - [Software Requirements](#software-requirements)
  - [Build and test](#build-and-test)
    - [Aircraft Performance Provider](#aircraft-performance-provider)
    - [FMS Test Bench Provider](#fms-test-bench-provider)
    - [Run a scenario](#run-a-scenario)
  - [Repository layout](#repository-layout)
  - [Continuous integration](#continuous-integration)
  - [Releases and packages](#releases-and-packages)
  - [Maintaining this documentation](#maintaining-this-documentation)
  - [References, license, and public release](#references-license-and-public-release)

## Introduction

TAFT started as a copy of the `master` branch of [MITRE's FMACM repository](https://github.com/mitre/FMACM), imported into a new repository with a clean Git history.
The new TAFT code uses the `mitre::oss::taft` C++ namespace, produces the `TAFT` executable, and an independent version sequence.

### Software Requirements

- A C++20 compiler, Git, and a build tool such as Make or Ninja.
- CMake 3.29 or newer.
  CI uses **3.31.10** to support the inherited dependency build scripts; use that version when reproducing CI locally.
- Internet access on the first configure, or a populated CPM source cache.
  CMake fetches the public dependencies automatically.
- An FMS test bench and an aircraft-performance provider with its data for simulation runs.
  The public build supports unit tests and `TAFT --version` with its defaults.

TAFT relies on MITRE's [aircraft_simulation_core](https://github.com/mitre/aircraft_simulation_core) to produce much of it's functionality.
Run manifests and scenario inputs use YAML (via [yaml-cpp](https://github.com/jbeder/yaml-cpp.git)).
The root [CMakeLists.txt](https://github.com/mitre/taft/blob/main/CMakeLists.txt) contains the dependency versions.

## Build and test

Run these commands from the TAFT repository root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DTAFT_BUILD_TESTING=ON
cmake --build build --target TAFT --parallel 2
./build/bin/TAFT --version
cmake --build build --target run_tests --parallel 2
```

The executable is **`build/bin/TAFT`**.
The test report is `build/unittest/taft_unit_test_results.xml`.
Tests run through the custom `run_tests` target, which builds the test executable and runs it with the correct resource directory.

The Makefile also provides convenient shortcuts for developers.

For an embedded library build without the command-line executable or tests:

```bash
cmake -S . -B build-library -DCMAKE_BUILD_TYPE=Release \
  -DTAFT_BUILD_EXECUTABLE=OFF -DTAFT_BUILD_TESTING=OFF
cmake --build build-library --target taft_framework --parallel 2
```

The framework's CMake alias is `mitre::oss::taft::framework`; the executable's alias is `mitre::oss::taft`.

Two key models are not provided by this software: aircraft performance and flight management system.
These are stubbed-out in this build.
Users must provide their own implementations to make this test framework useful.

### Aircraft Performance Provider

Propagating the aircraft dynamics requires an aircraft performance model implementation.
MITRE uses [Eurocontrol BADA v3.16](https://www.eurocontrol.int/model/bada) to satisfy this need.
`NullAircraftPerformance` is supplied so that the project can compile and run provider-independent tests, but its aircraft performance methods will throw when called.

> [!NOTE]
> 🧑‍💻 This software does not contain a BADA implemenation. You must provide your own.

Extend the pinned simcore [`mitre::oss::simcore::FixedMassAircraftPerformance` interface](https://github.com/mitre/aircraft_simulation_core/blob/2.1.2/include/public/FixedMassAircraftPerformance.h) in your provider library.

The existing CMake integration hooks are:

| Option | Purpose |
| --- | --- |
| `TAFT_BADA_TARGET` | Link an existing BADA implementation target and enable the BADA-specific loader path. |

A parent CMake project must define a supplied target before adding TAFT.
A custom provider must also connect its construction through the aircraft builder.
See [FrameworkAircraftLoader::BuildAircraftPerformance](https://github.com/mitre/taft/blob/main/ToacTestFramework/loaders/FrameworkAircraftLoader.cpp#L95-L102); linking a target alone does not register an arbitrary implementation with the command-line loader.

### FMS Test Bench Provider

TAFT is designed to run in an FMS Test Bench testing environment.
Therefore, TAFT does not contain a Flight Managament System or model of one.
Users must provide their own since that is the system targeted by test procedures.

> [!NOTE]
> 🧑‍💻 Developer details are coming on how this is expected to work...

### Run a scenario

The [entry point](https://github.com/mitre/taft/blob/main/ToacTestFramework/taft.cpp) accepts exactly one argument: either `--version` or a configuration file.

A configuration file lists one or more scenario YAML files in execution order:

```yaml
scenarios:
  - test-framework-scenario.yaml
```

Each scenario YAML file contains a nonempty aircraft list.
For example:

```yaml
bada_data_path: /path/to/bada
aircraft:
  - ac_type: REPLACE_WITH_AIRCRAFT_CODE
    speed_management_type: pitch
    env_csv_file: example-weather.csv
```

The [Run_Files directory](https://github.com/mitre/taft/tree/main/Run_Files) contains YAML templates and example CSV files.

To run this example, use:

```bash
./build/bin/TAFT Run_Files/test-framework-configuration.yaml
```

The command-line file path resolves from the working directory.
Paths inside each YAML file resolve relative to that file, including scenario paths in the manifest and CSV/provider paths in scenarios.
Absolute paths are accepted.
CSV output remains in the working directory; output names use the scenario filename without its `.yaml` or `.yml` extension.
Each scenario writes `<scenario>_AcStates.csv`.
Multi-aircraft runs combine all aircraft in that file and prepend an `acid` column.
IDs start at 1 in YAML aircraft order, and rows are grouped by aircraft with increasing times within each aircraft.
A run rejects colliding output names before simulating; use distinct scenario filenames within a manifest.

Logging is configured by `log4cplus.properties`; the repository and binary packages include a starting configuration.

## Repository layout

| Location | Contents |
| --- | --- |
| `ToacTestFramework/` | Scenario execution, readers, loaders, writers, and the command-line entry point. |
| `include/framework/` | Framework headers and builder interfaces. |
| `unittest/` | GoogleTest sources and public test resources. |
| `Run_Files/` | YAML run/scenario templates and CSV inputs. |
| `.cmake/` | Dependency helpers, release-version validation, and packaging setup. |
| `.github/workflows/` | CI, shared builds, and release publication. |
| `docs/` | This guide and the GitHub Pages configuration. |
| `AGENTS.md` | Repository guidance for coding agents. |

## Continuous integration

GitHub Actions builds TAFT, runs unit tests, and checks extracted binary packages on `ubuntu-latest`, `macos-latest`, and Rocky Linux 9.
The Rocky job is named `rocky-latest` and runs in `rockylinux:9` on an Ubuntu host; that container tag tracks the latest minor release in the Rocky Linux 9 series.

The workflow layout follows `aircraft_simulation_core`:

- [ci.yml](https://github.com/mitre/taft/blob/main/.github/workflows/ci.yml) validates PRs targeting `main`, pushes to `main`, and merge-queue groups.
- [build.yml](https://github.com/mitre/taft/blob/main/.github/workflows/build.yml) provides the shared build, unit-test, and package-check matrix.
- [release.yml](https://github.com/mitre/taft/blob/main/.github/workflows/release.yml) validates pushed version tags and publishes tested packages.

CI also builds this guide with GitHub's Jekyll Pages builder.
The **`CI required`** check passes only when the documentation build and the complete platform matrix succeed.
Select that check in the `main` ruleset.
Platform jobs upload their test reports and binary archives; the docs job uploads a rendered site preview.

## Releases and packages

Download published packages from [GitHub Releases](https://github.com/mitre/taft/releases).

Tags must match the numeric project version in `CMakeLists.txt`.
Both `0.0.1` and `v0.0.1` are supported; a suffix such as `v0.0.1-rc.1` creates a prerelease.
The tagged commit must be the checkout being validated.
Stable release commits must be reachable from `main`; prereleases can test unmerged branch commits.

After merging the intended release commit into `main`, create and push its tag:

```bash
git tag v0.0.1
git push origin v0.0.1
```

Tag validation and all three platform builds must pass before publication.
CI assembles a draft release, attaches three binary archives, a source archive, and `SHA256SUMS`, then publishes it with generated notes.
Drafts can be resumed; published releases are not replaced.
Notes group changes by breaking changes, features, fixes, documentation, and other changes.

Binary archives are named `taft-VERSION-PLATFORM-ARCH.tar.gz`.
They include `bin/TAFT`, logging configuration, this guide, example inputs, and license notices.
Extract an archive matching your OS and architecture and run `./bin/TAFT --version` from the extracted top-level directory.
Providers and licensed performance data are supplied separately.

To build a binary archive locally after compiling TAFT:

```bash
cpack --config build/CPackConfig.cmake -B build/packages
```

## Maintaining this documentation

The published site is [mitre.github.io/taft](https://mitre.github.io/taft/).
GitHub Pages publishes the `docs` folder from `main`.
Merging documentation changes into `main` automatically triggers the Pages build and deployment; no separate website repository or manual HTML edits are needed.

Edit **`docs/README.md`** for the guide and **`docs/_config.yml`** for its title, description, theme, and `/taft` base path.
Keep the root README brief and point it here.
Small-screen styling lives in `docs/assets/css/style.scss` and extends the existing Minimal theme.
Use full GitHub URLs for repository files outside `docs` so that those links work on both GitHub and the published site.
Retain FMACM URLs only for upstream provenance and explicitly deferred legacy references.

Open a PR to preview the documentation build before merging.
The `Documentation` job checks the generated homepage and uploads a `documentation-preview` artifact.
Production publication continues through the existing Pages `main:/docs` setting; the PR preview does not deploy the site.

## References, license, and public release

- MITRE's [point-mass aircraft-model derivation](https://www.mitre.org/publications/technical-papers/derivation-of-a-point-mass-aircraft-model-used-for-fast-time) documents the inherited model background.
- [RTCA](https://www.rtca.org) publishes the applicable standards, including DO-328B and DO-361A.
  Consult those documents for requirements and applicability.
- TAFT is distributed under the [Apache License 2.0](https://github.com/mitre/taft/blob/main/LICENSE).

> This is the copyright work of The MITRE Corporation, and was produced for the U. S. Government under
> Contract Number 693KA8-22-C-00001, and is subject to Federal Aviation Administration Acquisition
> Management System Clause 3.5-13, Rights In Data-General (Oct. 2014), Alt. III and Alt. IV (Jan.
> 2009).
>
> No other use other than that granted to the U. S. Government, or to those acting on behalf of
> the U. S. Government, under that Clause is authorized without the express written permission of The
> MITRE Corporation.
>
> For further information, please contact The MITRE Corporation, Contracts
> Management Office, 7515 Colshire Drive, McLean, VA 22102-7539, (703) 983-6000.
>
> (c) 2026 The MITRE Corporation. All Rights Reserved.
>
> Approved for Public Release; Distribution Unlimited. 26-2350

MITRE requests that deployments or embedded uses be reported to [opensource@mitre.org](mailto:opensource@mitre.org).
Questions about MITRE open source technologies can be sent to the same address.
