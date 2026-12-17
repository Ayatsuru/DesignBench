# DesignBench

**DesignBench** is a Technical Design portfolio project developed in **Unreal Engine 5.7**, using C++ and Blueprints.

It explores how designer-facing tools and data-driven gameplay systems can support faster iteration, validation, and combat balancing.

The project demonstrates a complete workflow: **define entities, validate their data, simulate combat, adjust parameters and save your new balancing.**

## Project Overview

DesignBench was created as a practical exploration of Technical Design workflows, focusing on the relationship between gameplay systems, designer tools, and Unreal Engine architecture.

Rather than developing a complete game, the project focuses on two complementary systems:

1. **Entity Database:** A data-driven framework for authoring, discovering, filtering, and validating gameplay entities.
2. **Combat Balancing Sandbox:** A controlled 1v1 simulation environment where designers can test and adjust combat statistics.

The goal is to enable designers to experiment with gameplay parameters without repeatedly modifying gameplay code.

## Key Features

### 1. Data-Driven Entity Definitions

Entities are described through `UEntityDefinition`, a `UPrimaryDataAsset` containing:

- Display name and description
- Gameplay Tags
- Soft Actor Class reference
- Combat statistics for combat-capable entities

Unreal Engine's Asset Manager handles Primary Asset discovery.

A dedicated `UEntityCatalogSubsystem` provides runtime access to entity definitions, including filtering through `FGameplayTagQuery`.

New entities can be introduced through Data Assets without modifying the systems consuming them.

### 2. Editor Database & Validation Tools

A dedicated Editor Utility Widget provides a designer-facing interface for browsing and validating entity definitions.

Features include:

- Entity discovery and database refresh
- Name and Gameplay Tag filtering
- Direct asset opening and Content Browser navigation
- Individual entity validation feedback
- Validation summaries
- Full-project entity database auditing

Validation covers required properties, Gameplay Tag requirements, naming conventions, and asset locations.

The full-project audit uses the Asset Registry to identify entity definitions that might otherwise be missed by the configured Primary Asset discovery rules.

Editor-specific functionality is implemented separately from runtime gameplay systems.

### 3. Combat Balancing Sandbox

A 1v1 sandbox allows designers to select two combatants and simulate an automated duel.

Combatants use four configurable statistics:

- `MaxHealth`
- `AttackDamage`
- `AttackSpeed`
- `Armor`

The simulation supports:

- Automated attack resolution
- Health tracking and death detection
- Victory and draw conditions
- Simultaneous attack resolution
- Duel state management
- Playback speeds of 0.5×, 1×, 2× and 4×
- Pause and resume controls

**Attack timing is handled through a deterministic, event-driven simulation.**

Under identical starting conditions, the simulation produces consistent combat outcomes and simulated durations regardless of playback speed.

This allows designers to compare balancing adjustments without results being affected by frame-dependent attack timing.

### 4. Runtime Combat Inspector

A runtime inspector exposes combat statistics for rapid balancing iteration.

Designers can:

- Inspect the selected combatants' statistics
- Modify combat parameters between duels
- Restart simulations using adjusted values
- Compare results after balancing changes

Runtime adjustments remain separate from the original Data Asset values until explicitly saved.

This allows experimentation without immediately modifying the source data.

### 5. Apply to Source Asset

An Editor-only workflow allows designers to persist successful runtime balancing adjustments directly into their source `UEntityDefinition` assets.

The workflow includes:

- Explicit confirmation before applying changes
- A comparison between source and runtime values
- Validation before saving
- Persistence of updated combat statistics

The implementation uses a delegate-based bridge between the Runtime and Editor modules.

This keeps Editor-specific asset modification APIs outside the runtime gameplay module.

**Note:** This feature is intended for use inside Unreal Editor during Play-in-Editor (PIE), not in packaged builds. It requires asset saving during PIE to be enabled through `Editor.AllowSavingAssetsDuringPIE=1`.

## Technical Architecture

The project separates runtime functionality from editor-specific tooling.

### DesignBench — Runtime Module

Contains:

- `UEntityDefinition` — Data-driven entity definitions
- `FCombatStats` — Configurable combat statistics
- `UEntityCatalogSubsystem` — Runtime entity discovery and queries
- `UCombatStatsComponent` — Combat statistics and runtime health management
- `ADuelManager` — Duel lifecycle and combat simulation
- `ICombatantPresentationInterface` — Presentation-related communication
- `FDesignBenchEditorBridge` — Delegate-based communication with Editor functionality

### DesignBenchEditor — Editor Module

Contains:

- `UEntityDatabaseEditorSubsystem` — Entity database management and inspection
- Editor-specific validation tools
- Project-wide asset auditing
- Source Data Asset modification and persistence

The Editor module registers the save callback used by the runtime bridge.

This architecture keeps gameplay systems independent from editor-only APIs.

## Technologies & Concepts

- Unreal Engine 5.7
- C++
- Blueprints and UMG
- Primary Data Assets
- Asset Manager
- Gameplay Tags and Gameplay Tag Queries
- Game Instance and Editor Subsystems
- Actor Components
- C++ Interfaces and Delegates
- Editor Utility Widgets
- Unreal Data Validation
- Asset Registry
- Event-driven combat simulation

## Project Setup

### Requirements

- Unreal Engine 5.7
- A compatible C++ development environment (developed using Visual Studio 2022 on Windows)
- The required third-party presentation assets from Fab

### Third-Party Assets

DesignBench uses character and animation assets from Epic Games' **Paragon** collection for visual presentation.

These assets are **not included in this repository** and must be obtained separately through Fab.
The asset name in Fab is :
Paragon: Wraith
The Fab adress is :
https://www.fab.com/listings/17e0840f-8651-4933-bd6d-211a34b1dd17
Once installed, it shall automatically implement the proper SkeletalMesh and Blueprint Animation.

These third-party assets are used for presentation purposes and are not part of the project's original gameplay architecture.

### Building and Running

1. Clone or download the repository.
2. Obtain and install the required Fab assets.
3. Generate the Unreal project files if necessary.
4. Build the project using a compatible C++ toolchain.
5. Open the project in Unreal Engine 5.7.
6. Open the demonstration level and start Play-in-Editor.

The editor database tools can be accessed separately from the runtime combat sandbox.

## Project Scope

DesignBench is a focused portfolio demonstration, not a production-ready combat framework.

The duel system intentionally limits combat to two stationary participants. This keeps the implementation focused on the designer iteration workflow rather than movement, AI, animation systems, or complex combat mechanics.

The architecture and technical decisions are documented separately to explain the reasoning behind the implementation.

## Author

**Julien Cucco**

Technical Designer | Gameplay Systems & Tools

Developed as a personal portfolio project.
