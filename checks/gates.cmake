# Default regression groups from docs/porting-guide.md. The optional
# campaign matrices retain separate labels so these timings stay comparable.
set_tests_properties(
    check-assets check-map check-mission-palette check-tiles check-panels
    check-surface-commands check-display-queue window-logo
    PROPERTIES LABELS gate-assets)

set_tests_properties(
    check-tables check-mission-reset check-loading check-objects check-startup check-ai
    check-front-startup check-language check-profile-loop window-good window-bad
    PROPERTIES LABELS gate-mission-start)

set_tests_properties(
    check-rng check-mission-step check-state-checksum check-object-frames check-site-search
    check-computer-cards check-blast-queue check-overrun check-computer-base check-occupancy
    check-order-alias check-industry check-carrier check-battle-cards check-power-up
    check-demolition check-weapon check-ray check-removal check-fire-span check-fragments
    check-particle-light check-projectile check-shots check-stray-shots
    check-special-effects check-early-effect check-effect-lifetime check-effect-motion
    check-emplacement check-repair check-ground-motion check-ground-path check-production
    PROPERTIES LABELS gate-simulation)

set_tests_properties(
    check-profile-orders check-mission-loop check-live-loop check-campaign-loop check-campaign-orders
    check-field-loop check-boot-loop check-launch-loop check-jive-loop check-jive-orders check-play-loop
    check-orders-loop check-next-loop check-victory-loop check-mission-clear
    check-restart-loop check-mission-flow check-focus-restore window-launch window-mission
    PROPERTIES LABELS gate-live-loop)

set_tests_properties(
    check-front-menu check-menu check-mission-options check-player-chat check-player-list
    check-unit-draw check-player-controls check-window-orders check-edge-orders
    check-building-drag check-panel-drag check-indoor-window check-indoor-scroll
    check-window-input check-group-orders check-indoor-orders check-screen-capture
    check-map-editor window-menu window-title-menu window-resize
    PROPERTIES LABELS gate-ui)

set_tests_properties(
    check-mixer check-xm check-samples check-ws1 check-soundtrack check-scalar-tracker
    check-tracker check-xm-heap check-device-audio check-window-audio check-transition-audio
    check-opening-audio check-boot-audio check-gameplay-audio check-movie-audio check-next-audio check-victory-audio
    check-mission-audio check-wave-formats check-menu-audio audio-mission audio-position
    audio-countdown audio-click audio-xm window-cinematic
    PROPERTIES LABELS gate-media)

set_tests_properties(
    check-save check-slot-startup check-switch-slot check-save-orders check-resume-loop
    PROPERTIES LABELS gate-saves)

set_tests_properties(
    check-executable-survey check-data-path check-verification-catalog
    check-mutation-catalog core-headers
    PROPERTIES LABELS gate-infrastructure)
