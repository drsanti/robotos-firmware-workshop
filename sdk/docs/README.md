# ROBOTOS Firmware SDK — production and workshop upgrade
Status: proposed specification for implementation; no hardware acceptance implied.
Baseline inspected: 2e2803a21c467460798df41fa790108c695f6336 (main). Recheck current local work before implementation.

Goal: reusable closed-source binary ESP-IDF SDK for smart devices, HMI, robotics, automation, Industrial IoT and standalone Edge AI. The three-hour firmware workshop is an initial use case, not a separate runtime. Full-stack and automation workshops are independent cohorts using compatible reference firmware.

Read [Requirements](REQUIREMENTS.md), [Architecture and API](ARCHITECTURE-API.md), [Model and event contract](MODEL-EVENT-CONTRACT.md), [Distribution and integrations](DISTRIBUTION-INTEGRATION.md), [Roadmap and milestones](ROADMAP.md), [Acceptance](ACCEPTANCE.md), [Workshop](WORKSHOP.md), [Agent implementation prompt](AGENT-PROMPT.md), and [Status](STATUS.md).

The model contract expressly separates class name, semantic role and event policy. Idle is a label, not necessarily background. Background is an optional role. No fixed gestures, fixed class order or compulsory idle class for all models. API samples are target designs, not claims of existing symbols.
