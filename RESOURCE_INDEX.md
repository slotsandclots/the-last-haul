# Resource index: The Last Haul

A one-page cheat sheet. Check it before building anything new, and read only the one to three entries that fit the task.

This is a baseline, not a cage. If an entry is outdated or weak, or you know a better approach or open-source tool, do not force the local file. Pitch the upgrade to the user in plain English first, then write code.

The external links come from a public list of free game-dev resources (offsyntax on X, 19 Dec 2026). The licence notes are that list's claims and have not been checked here. Confirm the licence on the site itself before anything is added to the game, and record where each added asset came from.

## Inside this project

| Task | Read this |
| --- | --- |
| How the game plays today, controls, contracts, prices | `README.md` |
| Overall game design | `Documentation/The_Last_Haul_Design_v0.2.md` |
| Long-term plan and risks | `Documentation/The Last Haul - Pre-production Assessment and Roadmap.md` |
| Truck, cab and first drive | `Documentation/Phase 1.md`, `Documentation/Milestone 1.md` |
| Freight board, mill, service station | `Documentation/M2_M3_Spec.md`, `Documentation/Milestone 2-3.md` |
| Routes, industry stock, weather, time of day, encounters | `Documentation/M4_M5_Spec.md`, `Documentation/Milestone 4-5.md` |
| Flatbed, radio, overlook, cab paint, options | `Documentation/M6_Spec.md`, `Documentation/Milestone 6.md` |
| What each milestone looked like | the `.png` screenshots in `Documentation/` |
| Build or package the game | `Build Unreal.cmd`, `Package Unreal.cmd` |
| Create or change surface materials by script | `Tools/Materials.py` |
| Game code | `Source/` |
| Game content inside Unreal | `Content/Haul` |

## Outside references

### Roads, scenery and lighting

| Task | Resource | Licence (as claimed) |
| --- | --- | --- |
| Asphalt, gravel, concrete, rusted metal, timber, bark | ambientCG: https://ambientcg.com/ | CC0 |
| Sky lighting for morning, dusk, night and overcast; scanned rocks, logs, props | Poly Haven: https://polyhaven.com/ | CC0 |
| Roadside props and vehicle stand-ins | Kenney: https://kenney.nl/assets | CC0 |
| Ready 3D models with a machine-readable catalogue | Open Source 3D Assets: https://github.com/ToxSam/open-source-3D-assets | CC0 registry, check per pack |
| Make a custom surface material | Material Maker: https://www.materialmaker.org/ | MIT |
| Shrink or tidy a model before import | glTF-Transform: https://gltf-transform.dev/ | MIT |

### Weather and effects

| Task | Resource | Licence (as claimed) |
| --- | --- | --- |
| River fog, exhaust smoke, dust | EmberGen free VDBs (search "JangaFX free VDB") | CC0 |
| Rain, spray and spark effects | Effekseer: https://effekseer.github.io/en/ | MIT |
| Ideas for water, clouds and sky (written for the web, so reference only) | Tidewater: https://github.com/dgreenheck/tidewater | MIT |

### Driving feel

| Task | Resource | Licence (as claimed) |
| --- | --- | --- |
| How another open project handles vehicle physics (web-based, reference only) | Bruno Simon Folio 2025: https://github.com/brunosimon/folio-2025 | MIT |

### People

| Task | Resource | Licence (as claimed) |
| --- | --- | --- |
| Standing, waving and repair animations for roadside characters | Mixamo: https://www.mixamo.com/ | Free account, closed source |
| Hand poses on the wheel and gear lever | Handcraft: https://kevintngo.github.io/handcraft/ | MIT |

### Sound

| Task | Resource | Licence (as claimed) |
| --- | --- | --- |
| Diesel engines, air brakes, rain on a roof, wipers, yards | Sonniss GDC Bundle: https://sonniss.com/gameaudiogdc/ | Royalty-free, no credit, no AI training |
| Any specific sound effect | Freesound: https://freesound.org/ | Filter by CC0 |
| Radio music and loops | OpenGameArt: https://opengameart.org/ | Filter by CC0 |
| Quick dashboard beeps and menu clicks | ChipTone: https://sfbgames.itch.io/chiptone | Free tool, CC0 output |

### Menus and screens

| Task | Resource |
| --- | --- |
| How other games lay out dispatch boards, garages, dashboards | Game UI Database: https://www.gameuidatabase.com/ , Interface In Game: https://interfaceingame.com/ |
| Icons (credit required, CC BY 3.0) | Game-icons.net: https://game-icons.net/ |
| Accessibility checklist | Game Accessibility Guidelines: https://gameaccessibilityguidelines.com/ |

### Layout, code and troubleshooting

| Task | Resource |
| --- | --- |
| Laying out roads, yards and landmarks | The Level Design Book: https://book.leveldesignbook.com/ |
| How to organise game code | Game Programming Patterns: https://gameprogrammingpatterns.com/ |
| Route finding and map maths | Red Blob Games: https://www.redblobgames.com/ |
| Find out why a frame draws slowly or wrongly | RenderDoc: https://renderdoc.org/ |
| Directory of 3D helper skills and connectors for AI agents | Awesome 3D Skills: https://github.com/zhuyansen/awesome-3d-skills (review before installing anything) |
