# Plain C++ harness: no MFC and no third-party framework. The CRT is pinned
# locally (not inherited from app/) so the harness also avoids CRT DLLs.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_executable(simcity2000_tests
    test_main.cpp
    test_city_file.cpp
    test_sprite_bank.cpp
    test_text_bank.cpp
    test_render.cpp
    test_map_renderer.cpp
    test_map_navigation.cpp)
target_link_libraries(simcity2000_tests PRIVATE sc2k_core)

add_executable(simcity2000_tool_tests test_tool_hit.cpp)
target_link_libraries(simcity2000_tool_tests PRIVATE sc2k_core)
add_test(NAME ToolHitTest COMMAND simcity2000_tool_tests)

add_executable(simcity2000_picking_tests test_map_picking.cpp)
target_link_libraries(simcity2000_picking_tests PRIVATE sc2k_core)
add_test(NAME MapPicking COMMAND simcity2000_picking_tests)

add_executable(simcity2000_rotation_tests test_map_rotation.cpp)
target_link_libraries(simcity2000_rotation_tests PRIVATE sc2k_core)
add_test(NAME MapRotation COMMAND simcity2000_rotation_tests)

add_executable(simcity2000_underground_map_tests test_underground_map.cpp)
target_link_libraries(simcity2000_underground_map_tests PRIVATE sc2k_core)
add_test(NAME UndergroundMap COMMAND simcity2000_underground_map_tests)

add_executable(simcity2000_data_map_tests test_data_map.cpp)
target_link_libraries(simcity2000_data_map_tests PRIVATE sc2k_core)
add_test(NAME DataMap COMMAND simcity2000_data_map_tests)

add_executable(simcity2000_palette_cycle_tests test_palette_cycle.cpp)
target_link_libraries(simcity2000_palette_cycle_tests PRIVATE sc2k_core)
add_test(NAME PaletteCycle COMMAND simcity2000_palette_cycle_tests)

add_executable(simcity2000_status_tests test_status_snapshot.cpp)
target_link_libraries(simcity2000_status_tests PRIVATE sc2k_core)
add_test(NAME StatusSnapshot COMMAND simcity2000_status_tests)

add_executable(simcity2000_query_tests test_query_tile.cpp)
target_link_libraries(simcity2000_query_tests PRIVATE sc2k_core)
add_test(NAME QueryTile COMMAND simcity2000_query_tests)

add_executable(simcity2000_palette_routing_tests test_palette_routing.cpp)
target_link_libraries(simcity2000_palette_routing_tests PRIVATE sc2k_core)
add_test(NAME PaletteRouting COMMAND simcity2000_palette_routing_tests)

add_executable(simcity2000_edit_tests test_edit_commit.cpp)
target_link_libraries(simcity2000_edit_tests PRIVATE sc2k_core)
add_test(NAME EditCommit COMMAND simcity2000_edit_tests)
set_tests_properties(EditCommit PROPERTIES SKIP_RETURN_CODE 77)

add_executable(simcity2000_clearance_tests test_clearance.cpp)
target_link_libraries(simcity2000_clearance_tests PRIVATE sc2k_core)
add_test(NAME Clearance COMMAND simcity2000_clearance_tests)
set_tests_properties(Clearance PROPERTIES SKIP_RETURN_CODE 77)

add_executable(simcity2000_simulation_tests test_simulation.cpp)
target_link_libraries(simcity2000_simulation_tests PRIVATE sc2k_core)
add_test(NAME Simulation COMMAND simcity2000_simulation_tests)

add_executable(simcity2000_state_tests test_simulation_state.cpp)
target_link_libraries(simcity2000_state_tests PRIVATE sc2k_core)
add_test(NAME SimulationState COMMAND simcity2000_state_tests)

add_executable(simcity2000_funding_tests test_funding.cpp)
target_link_libraries(simcity2000_funding_tests PRIVATE sc2k_core)
add_test(NAME Funding COMMAND simcity2000_funding_tests)

add_executable(simcity2000_growth_access_tests test_growth_access.cpp)
target_link_libraries(simcity2000_growth_access_tests PRIVATE sc2k_core)
add_test(NAME GrowthAccess COMMAND simcity2000_growth_access_tests)

add_executable(simcity2000_growth_transport_tests test_growth_transport.cpp)
target_link_libraries(simcity2000_growth_transport_tests PRIVATE sc2k_core)
add_test(NAME GrowthTransport COMMAND simcity2000_growth_transport_tests)

add_executable(simcity2000_building_mutation_tests test_building_mutation.cpp)
target_link_libraries(simcity2000_building_mutation_tests PRIVATE sc2k_core)
if(SC2K_DEMO_DIR)
    target_compile_definitions(simcity2000_building_mutation_tests PRIVATE SC2K_EXPECT_BUILDING_TABLES=1)
else()
    target_compile_definitions(simcity2000_building_mutation_tests PRIVATE SC2K_EXPECT_BUILDING_TABLES=0)
endif()
add_test(NAME BuildingMutation COMMAND simcity2000_building_mutation_tests)

add_executable(simcity2000_growth_expansion_tests test_growth_expansion.cpp)
target_link_libraries(simcity2000_growth_expansion_tests PRIVATE sc2k_core)
if(SC2K_DEMO_DIR)
    target_compile_definitions(simcity2000_growth_expansion_tests PRIVATE SC2K_EXPECT_BUILDING_TABLES=1)
else()
    target_compile_definitions(simcity2000_growth_expansion_tests PRIVATE SC2K_EXPECT_BUILDING_TABLES=0)
endif()
add_test(NAME GrowthExpansion COMMAND simcity2000_growth_expansion_tests)

add_executable(simcity2000_rci_growth_tests test_rci_growth.cpp)
target_link_libraries(simcity2000_rci_growth_tests PRIVATE sc2k_core)
if(SC2K_DEMO_DIR)
    target_compile_definitions(simcity2000_rci_growth_tests PRIVATE SC2K_EXPECT_BUILDING_TABLES=1)
else()
    target_compile_definitions(simcity2000_rci_growth_tests PRIVATE SC2K_EXPECT_BUILDING_TABLES=0)
endif()
add_test(NAME RciGrowthTile COMMAND simcity2000_rci_growth_tests)

add_executable(simcity2000_growth_wear_tests test_growth_wear.cpp)
target_link_libraries(simcity2000_growth_wear_tests PRIVATE sc2k_core)
add_test(NAME GrowthTransportWear COMMAND simcity2000_growth_wear_tests)

add_executable(simcity2000_special_zone_tests test_special_zone.cpp)
target_link_libraries(simcity2000_special_zone_tests PRIVATE sc2k_core)
if(SC2K_DEMO_DIR)
    target_compile_definitions(simcity2000_special_zone_tests PRIVATE SC2K_EXPECT_SPECIAL_TABLES=1)
else()
    target_compile_definitions(simcity2000_special_zone_tests PRIVATE SC2K_EXPECT_SPECIAL_TABLES=0)
endif()
add_test(NAME SpecialZonePlacement COMMAND simcity2000_special_zone_tests)

add_executable(simcity2000_military_growth_tests test_military_growth.cpp)
target_link_libraries(simcity2000_military_growth_tests PRIVATE sc2k_core)
if(SC2K_DEMO_DIR)
    target_compile_definitions(simcity2000_military_growth_tests PRIVATE SC2K_EXPECT_SPECIAL_TABLES=1)
else()
    target_compile_definitions(simcity2000_military_growth_tests PRIVATE SC2K_EXPECT_SPECIAL_TABLES=0)
endif()
add_test(NAME MilitaryGrowth COMMAND simcity2000_military_growth_tests)

add_executable(simcity2000_entity_creation_primitive_tests test_entity_creation_primitives.cpp)
target_link_libraries(simcity2000_entity_creation_primitive_tests PRIVATE sc2k_core)
add_test(NAME EntityCreationPrimitives COMMAND simcity2000_entity_creation_primitive_tests)

add_executable(simcity2000_airport_seaport_creation_tests test_airport_seaport_creation.cpp)
target_link_libraries(simcity2000_airport_seaport_creation_tests PRIVATE sc2k_core)
add_test(NAME AirportSeaportCreation COMMAND simcity2000_airport_seaport_creation_tests)

add_executable(simcity2000_port_growth_tests test_port_growth.cpp)
target_link_libraries(simcity2000_port_growth_tests PRIVATE sc2k_core)
add_test(NAME PortGrowth COMMAND simcity2000_port_growth_tests)

add_executable(simcity2000_entity_transport_tests test_entity_transport.cpp)
target_link_libraries(simcity2000_entity_transport_tests PRIVATE sc2k_core)
if(SC2K_DEMO_DIR)
    target_compile_definitions(simcity2000_entity_transport_tests PRIVATE SC2K_EXPECT_ENTITY_TRANSPORT_TABLES=1)
else()
    target_compile_definitions(simcity2000_entity_transport_tests PRIVATE SC2K_EXPECT_ENTITY_TRANSPORT_TABLES=0)
endif()
add_test(NAME EntityTransport COMMAND simcity2000_entity_transport_tests)

add_executable(simcity2000_growth_vehicle_tests test_growth_vehicles.cpp)
target_link_libraries(simcity2000_growth_vehicle_tests PRIVATE sc2k_core)
if(SC2K_DEMO_DIR)
    target_compile_definitions(simcity2000_growth_vehicle_tests PRIVATE SC2K_EXPECT_ENTITY_TRANSPORT_TABLES=1)
else()
    target_compile_definitions(simcity2000_growth_vehicle_tests PRIVATE SC2K_EXPECT_ENTITY_TRANSPORT_TABLES=0)
endif()
add_test(NAME GrowthVehicles COMMAND simcity2000_growth_vehicle_tests)

add_executable(simcity2000_growth_metadata_tests test_growth_metadata.cpp)
target_link_libraries(simcity2000_growth_metadata_tests PRIVATE sc2k_core)
add_test(NAME GrowthMetadata COMMAND simcity2000_growth_metadata_tests)

add_executable(simcity2000_bridge_segment_tests test_bridge_segment.cpp)
target_link_libraries(simcity2000_bridge_segment_tests PRIVATE sc2k_core)
add_test(NAME BridgeSegmentQuery COMMAND simcity2000_bridge_segment_tests)

add_executable(simcity2000_bridge_removal_span_tests test_bridge_removal_span.cpp)
target_link_libraries(simcity2000_bridge_removal_span_tests PRIVATE sc2k_core)
add_test(NAME BridgeRemovalSpan COMMAND simcity2000_bridge_removal_span_tests)

add_executable(simcity2000_bridge_chain_tests test_bridge_chain.cpp)
target_link_libraries(simcity2000_bridge_chain_tests PRIVATE sc2k_core)
add_test(NAME BridgeChainRemoval COMMAND simcity2000_bridge_chain_tests)

add_executable(simcity2000_tunnel_removal_tests test_tunnel_removal.cpp)
target_link_libraries(simcity2000_tunnel_removal_tests PRIVATE sc2k_core)
add_test(NAME TunnelRemoval COMMAND simcity2000_tunnel_removal_tests)

add_executable(simcity2000_catalog_tests test_building_catalog.cpp)
target_link_libraries(simcity2000_catalog_tests PRIVATE sc2k_core)
add_test(NAME BuildingCatalog COMMAND simcity2000_catalog_tests)

add_executable(simcity2000_layer_tests test_map_layers.cpp)
target_link_libraries(simcity2000_layer_tests PRIVATE sc2k_core)
add_test(NAME MapLayers COMMAND simcity2000_layer_tests)

add_executable(simcity2000_terrain_tests test_terrain_support.cpp)
target_link_libraries(simcity2000_terrain_tests PRIVATE sc2k_core)
add_test(NAME TerrainSupport COMMAND simcity2000_terrain_tests)

add_executable(simcity2000_power_tests test_power.cpp)
target_link_libraries(simcity2000_power_tests PRIVATE sc2k_core)
add_test(NAME Power COMMAND simcity2000_power_tests)

add_executable(simcity2000_water_tests test_water.cpp)
target_link_libraries(simcity2000_water_tests PRIVATE sc2k_core)
add_test(NAME Water COMMAND simcity2000_water_tests)

add_executable(simcity2000_initial_utility_tests test_initial_utilities.cpp)
target_link_libraries(simcity2000_initial_utility_tests PRIVATE sc2k_core)
add_test(NAME InitialUtilities COMMAND simcity2000_initial_utility_tests)

add_executable(simcity2000_session_tests test_simulation_session.cpp test_simulation_month.cpp)
target_link_libraries(simcity2000_session_tests PRIVATE sc2k_core)
add_test(NAME SimulationSession COMMAND simcity2000_session_tests)

add_executable(simcity2000_statistics_tests test_statistics.cpp)
target_link_libraries(simcity2000_statistics_tests PRIVATE sc2k_core)
add_test(NAME Statistics COMMAND simcity2000_statistics_tests)

add_executable(simcity2000_census_history_tests test_census_history.cpp)
target_link_libraries(simcity2000_census_history_tests PRIVATE sc2k_core)
add_test(NAME Census COMMAND simcity2000_census_history_tests census)
add_test(NAME Traffic COMMAND simcity2000_census_history_tests traffic)
add_test(NAME History COMMAND simcity2000_census_history_tests history)

add_executable(simcity2000_demand_tests test_demand.cpp)
target_link_libraries(simcity2000_demand_tests PRIVATE sc2k_core)
add_test(NAME Demand COMMAND simcity2000_demand_tests)

add_executable(simcity2000_callback_tests test_simulation_callbacks.cpp)
target_link_libraries(simcity2000_callback_tests PRIVATE sc2k_core)
add_test(NAME SimulationCallbacks COMMAND simcity2000_callback_tests)

add_executable(simcity2000_regional_tests test_regional.cpp)
target_link_libraries(simcity2000_regional_tests PRIVATE sc2k_core)
add_test(NAME Regional COMMAND simcity2000_regional_tests)

add_executable(simcity2000_industry_tests test_industry.cpp)
target_link_libraries(simcity2000_industry_tests PRIVATE sc2k_core)
add_test(NAME Industry COMMAND simcity2000_industry_tests)

add_executable(simcity2000_cohort_tests test_cohorts.cpp)
target_link_libraries(simcity2000_cohort_tests PRIVATE sc2k_core)
add_test(NAME Cohorts COMMAND simcity2000_cohort_tests)

add_executable(simcity2000_demographic_tests test_demographics.cpp)
target_link_libraries(simcity2000_demographic_tests PRIVATE sc2k_core)
add_test(NAME Demographics COMMAND simcity2000_demographic_tests)

add_executable(simcity2000_weather_tests test_weather.cpp)
target_link_libraries(simcity2000_weather_tests PRIVATE sc2k_core)
add_test(NAME Weather COMMAND simcity2000_weather_tests)

add_executable(simcity2000_notice_tests test_notices.cpp)
target_link_libraries(simcity2000_notice_tests PRIVATE sc2k_core)
add_test(NAME Notices COMMAND simcity2000_notice_tests)

add_executable(simcity2000_advisory_tests test_advisories.cpp)
target_link_libraries(simcity2000_advisory_tests PRIVATE sc2k_core)
add_test(NAME Advisories COMMAND simcity2000_advisory_tests)

add_executable(simcity2000_unlock_tests test_unlocks.cpp)
target_link_libraries(simcity2000_unlock_tests PRIVATE sc2k_core)
add_test(NAME Unlocks COMMAND simcity2000_unlock_tests)
add_test(NAME AvailabilitySetter COMMAND simcity2000_unlock_tests setter)

add_executable(simcity2000_tile_evolution_tests test_tile_evolution.cpp)
target_link_libraries(simcity2000_tile_evolution_tests PRIVATE sc2k_core)
add_test(NAME TileEvolution COMMAND simcity2000_tile_evolution_tests)

add_executable(simcity2000_monthly_callback_tests test_monthly_callback.cpp)
target_link_libraries(simcity2000_monthly_callback_tests PRIVATE sc2k_core)
add_test(NAME MonthlyCallback COMMAND simcity2000_monthly_callback_tests)
add_test(NAME Phase21 COMMAND simcity2000_monthly_callback_tests phase21)

add_executable(simcity2000_special_area_tests test_special_area.cpp)
target_link_libraries(simcity2000_special_area_tests PRIVATE sc2k_core)
add_test(NAME SpecialArea COMMAND simcity2000_special_area_tests)
add_test(NAME Milestones COMMAND simcity2000_special_area_tests milestones)
add_test(NAME MilestoneContinuation COMMAND simcity2000_special_area_tests milestone-continuation)
add_test(NAME Phase22 COMMAND simcity2000_special_area_tests phase22)

add_executable(simcity2000_terminal_tests test_terminal.cpp)
target_link_libraries(simcity2000_terminal_tests PRIVATE sc2k_core)
add_test(NAME Terminal COMMAND simcity2000_terminal_tests)
add_test(NAME Phase22Tail COMMAND simcity2000_terminal_tests tail)

add_executable(simcity2000_marker_sprite_tests test_marker_sprite.cpp)
target_link_libraries(simcity2000_marker_sprite_tests PRIVATE sc2k_core)
add_test(NAME MarkerSprite COMMAND simcity2000_marker_sprite_tests)

add_executable(simcity2000_entity_sprite_tests test_entity_sprite.cpp)
target_link_libraries(simcity2000_entity_sprite_tests PRIVATE sc2k_core)
add_test(NAME EntitySprite COMMAND simcity2000_entity_sprite_tests)
add_test(NAME EntitySpriteOriginalRules COMMAND simcity2000_entity_sprite_tests original-rules)

add_executable(simcity2000_sprite_metrics_tests test_sprite_metrics.cpp)
target_link_libraries(simcity2000_sprite_metrics_tests PRIVATE sc2k_core)
add_test(NAME SpriteMetrics COMMAND simcity2000_sprite_metrics_tests)

add_executable(simcity2000_viewport_traversal_tests test_viewport_traversal.cpp)
target_link_libraries(simcity2000_viewport_traversal_tests PRIVATE sc2k_core)
add_test(NAME ViewportTraversal COMMAND simcity2000_viewport_traversal_tests)

add_executable(simcity2000_surface_tile_tests test_surface_tile.cpp)
target_link_libraries(simcity2000_surface_tile_tests PRIVATE sc2k_core)
add_test(NAME SurfaceTilePrefix COMMAND simcity2000_surface_tile_tests)

add_executable(simcity2000_surface_sprite_tests test_surface_sprites.cpp)
target_link_libraries(simcity2000_surface_sprite_tests PRIVATE sc2k_core)
add_test(NAME SurfaceSprites COMMAND simcity2000_surface_sprite_tests)
add_test(NAME UndergroundSprites COMMAND simcity2000_surface_sprite_tests underground)
add_test(NAME ViewLabels COMMAND simcity2000_surface_sprite_tests labels)
add_test(NAME MixedViews COMMAND simcity2000_surface_sprite_tests mixed)
add_executable(simcity2000_phase23_tests test_phase23.cpp)
target_link_libraries(simcity2000_phase23_tests PRIVATE sc2k_core)
add_test(NAME Phase23 COMMAND simcity2000_phase23_tests)
add_executable(simcity2000_city_advice_tests test_city_advice.cpp)
target_link_libraries(simcity2000_city_advice_tests PRIVATE sc2k_core)
add_test(NAME CityAdvice COMMAND simcity2000_city_advice_tests)
add_executable(simcity2000_event_selection_tests test_event_selection.cpp)
target_link_libraries(simcity2000_event_selection_tests PRIVATE sc2k_core)
add_test(NAME EventSelection COMMAND simcity2000_event_selection_tests)
add_executable(simcity2000_demo_event_tests test_demo_events.cpp)
target_link_libraries(simcity2000_demo_event_tests PRIVATE sc2k_core)
add_test(NAME DemoEvents COMMAND simcity2000_demo_event_tests)
add_executable(simcity2000_heartbeat_tests test_heartbeat.cpp)
target_link_libraries(simcity2000_heartbeat_tests PRIVATE sc2k_core)
add_test(NAME Heartbeat COMMAND simcity2000_heartbeat_tests)
add_executable(simcity2000_clock_heartbeat_tests test_clock_heartbeat.cpp)
target_link_libraries(simcity2000_clock_heartbeat_tests PRIVATE sc2k_core)
add_test(NAME ClockHeartbeat COMMAND simcity2000_clock_heartbeat_tests)
add_executable(simcity2000_timer_wait_tests test_timer_wait.cpp)
target_link_libraries(simcity2000_timer_wait_tests PRIVATE sc2k_core)
add_test(NAME TimerWait COMMAND simcity2000_timer_wait_tests)
add_executable(simcity2000_win32_timer_wait_tests test_win32_timer_wait.cpp)
target_link_libraries(simcity2000_win32_timer_wait_tests PRIVATE sc2k_core)
add_test(NAME Win32TimerWait COMMAND simcity2000_win32_timer_wait_tests)
set_tests_properties(Win32TimerWait PROPERTIES TIMEOUT 10)
add_executable(simcity2000_phase24_tests test_phase24.cpp)
target_link_libraries(simcity2000_phase24_tests PRIVATE sc2k_core)
add_executable(simcity2000_disaster_tests test_disaster.cpp)
target_link_libraries(simcity2000_disaster_tests PRIVATE sc2k_core)
add_executable(simcity2000_disaster_effects_tests test_disaster_effects.cpp)
target_link_libraries(simcity2000_disaster_effects_tests PRIVATE sc2k_core)
add_test(NAME DisasterEffects COMMAND simcity2000_disaster_effects_tests)
add_test(NAME DisasterCommands COMMAND simcity2000_disaster_tests)
add_test(NAME Phase24 COMMAND simcity2000_phase24_tests)
add_executable(simcity2000_monthly_ledger_tests test_monthly_ledger.cpp)
target_link_libraries(simcity2000_monthly_ledger_tests PRIVATE sc2k_core)
add_test(NAME MonthlyLedger COMMAND simcity2000_monthly_ledger_tests)
add_executable(simcity2000_monthly_finance_tests test_monthly_finance.cpp)
target_link_libraries(simcity2000_monthly_finance_tests PRIVATE sc2k_core)
add_test(NAME MonthlyFinance COMMAND simcity2000_monthly_finance_tests)
add_executable(simcity2000_phase0_tests test_phase0.cpp)
target_link_libraries(simcity2000_phase0_tests PRIVATE sc2k_core)
add_test(NAME Phase0 COMMAND simcity2000_phase0_tests)
add_executable(simcity2000_phase0_callback_driver_tests test_phase0_callback_driver.cpp test_growth_callback_driver.cpp)
target_link_libraries(simcity2000_phase0_callback_driver_tests PRIVATE sc2k_core)
add_test(NAME Phase0CallbackDriver COMMAND simcity2000_phase0_callback_driver_tests)
add_executable(simcity2000_phase0_driver_reference_tests test_phase0_driver_reference.cpp)
target_link_libraries(simcity2000_phase0_driver_reference_tests PRIVATE sc2k_core)
add_test(NAME Phase0DriverReference COMMAND simcity2000_phase0_driver_reference_tests)
add_executable(simcity2000_annual_micro_tests test_annual_micro.cpp)
target_link_libraries(simcity2000_annual_micro_tests PRIVATE sc2k_core)
add_test(NAME AnnualMicro COMMAND simcity2000_annual_micro_tests)
add_executable(simcity2000_annual_plant_removal_tests test_annual_plant_removal.cpp)
target_link_libraries(simcity2000_annual_plant_removal_tests PRIVATE sc2k_core)
add_test(NAME AnnualPlantRemoval COMMAND simcity2000_annual_plant_removal_tests)
add_executable(simcity2000_footprint_removal_tests test_footprint_removal.cpp)
target_link_libraries(simcity2000_footprint_removal_tests PRIVATE sc2k_core)
add_test(NAME FootprintRemoval COMMAND simcity2000_footprint_removal_tests)
add_executable(simcity2000_removal_redraw_tests test_removal_redraw.cpp)
target_link_libraries(simcity2000_removal_redraw_tests PRIVATE sc2k_core)
add_test(NAME RemovalRedraw COMMAND simcity2000_removal_redraw_tests)
add_executable(simcity2000_plant_removal_tests test_plant_removal.cpp)
target_link_libraries(simcity2000_plant_removal_tests PRIVATE sc2k_core)
add_test(NAME PlantRemoval COMMAND simcity2000_plant_removal_tests)

add_executable(simcity2000_view_selection_tests test_view_selection.cpp)
target_link_libraries(simcity2000_view_selection_tests PRIVATE sc2k_core)
add_test(NAME ViewSelection COMMAND simcity2000_view_selection_tests)
add_executable(simcity2000_dirty_redraw_tests test_dirty_redraw.cpp)
target_link_libraries(simcity2000_dirty_redraw_tests PRIVATE sc2k_core)
add_test(NAME DirtyRedrawSelection COMMAND simcity2000_dirty_redraw_tests)
add_executable(simcity2000_dirty_redraw_lifecycle_tests test_dirty_redraw_lifecycle.cpp)
target_link_libraries(simcity2000_dirty_redraw_lifecycle_tests PRIVATE sc2k_core)
add_test(NAME DirtyRedrawLifecycle COMMAND simcity2000_dirty_redraw_lifecycle_tests)
add_executable(simcity2000_removal_explosion_tests test_removal_explosion.cpp)
target_link_libraries(simcity2000_removal_explosion_tests PRIVATE sc2k_core)
add_test(NAME RemovalExplosion COMMAND simcity2000_removal_explosion_tests)
add_executable(simcity2000_entity_dirty_tests test_entity_dirty.cpp)
target_link_libraries(simcity2000_entity_dirty_tests PRIVATE sc2k_core)
add_test(NAME EntityDirtyRegion COMMAND simcity2000_entity_dirty_tests)
add_executable(simcity2000_tile_dirty_tests test_tile_dirty.cpp)
target_link_libraries(simcity2000_tile_dirty_tests PRIVATE sc2k_core)
add_test(NAME TileDirtyRegion COMMAND simcity2000_tile_dirty_tests)
add_executable(simcity2000_underground_writer_tests test_underground_writer.cpp)
target_link_libraries(simcity2000_underground_writer_tests PRIVATE sc2k_core)
add_test(NAME UndergroundWriter COMMAND simcity2000_underground_writer_tests)
add_executable(simcity2000_terrain_reconstruction_tests test_terrain_reconstruction.cpp)
target_link_libraries(simcity2000_terrain_reconstruction_tests PRIVATE sc2k_core)
add_test(NAME TerrainReconstruction COMMAND simcity2000_terrain_reconstruction_tests)

add_executable(simcity2000_map_label_tests test_map_label.cpp)
target_link_libraries(simcity2000_map_label_tests PRIVATE sc2k_core)
add_test(NAME MapLabel COMMAND simcity2000_map_label_tests)

# Resolve the caller-supplied demo directory once so the golden tests get an
# absolute path. Relative paths are resolved against the repository root
# (simcity2000/tests/../..), matching -DSC2K_DEMO_DIR=work/win95.
set(_sc2k_test_demo_dir "")
if(SC2K_DEMO_DIR)
    if(IS_ABSOLUTE "${SC2K_DEMO_DIR}")
        set(_sc2k_test_demo_dir "${SC2K_DEMO_DIR}")
    else()
        set(_sc2k_test_demo_dir
            "${CMAKE_CURRENT_SOURCE_DIR}/../../${SC2K_DEMO_DIR}")
    endif()
    get_filename_component(_sc2k_test_demo_dir
        "${_sc2k_test_demo_dir}" ABSOLUTE)
    file(TO_CMAKE_PATH "${_sc2k_test_demo_dir}" _sc2k_test_demo_dir)
    target_compile_definitions(simcity2000_tests PRIVATE
        SC2K_DEMO_DIR="${_sc2k_test_demo_dir}")
    target_compile_definitions(simcity2000_simulation_tests PRIVATE
        SC2K_DEMO_DIR="${_sc2k_test_demo_dir}")
    target_compile_definitions(simcity2000_state_tests PRIVATE
        SC2K_DEMO_DIR="${_sc2k_test_demo_dir}")
    target_compile_definitions(simcity2000_regional_tests PRIVATE
        SC2K_DEMO_DIR="${_sc2k_test_demo_dir}")
    target_compile_definitions(simcity2000_industry_tests PRIVATE
        SC2K_DEMO_DIR="${_sc2k_test_demo_dir}")
    target_compile_definitions(simcity2000_demographic_tests PRIVATE
        SC2K_DEMO_DIR="${_sc2k_test_demo_dir}")
    target_compile_definitions(simcity2000_weather_tests PRIVATE
        SC2K_DEMO_DIR="${_sc2k_test_demo_dir}")
    target_compile_definitions(simcity2000_demand_tests PRIVATE
        SC2K_DEMO_DIR="${_sc2k_test_demo_dir}")
    target_compile_definitions(simcity2000_monthly_callback_tests PRIVATE
        SC2K_DEMO_DIR="${_sc2k_test_demo_dir}")
    target_compile_definitions(simcity2000_sprite_metrics_tests PRIVATE
        SC2K_DEMO_DIR="${_sc2k_test_demo_dir}")
    target_compile_definitions(simcity2000_entity_sprite_tests PRIVATE
        SC2K_DEMO_DIR="${_sc2k_test_demo_dir}")
    target_compile_definitions(simcity2000_entity_dirty_tests PRIVATE
        SC2K_DEMO_DIR="${_sc2k_test_demo_dir}")
    target_compile_definitions(simcity2000_tile_dirty_tests PRIVATE
        SC2K_DEMO_DIR="${_sc2k_test_demo_dir}")
    target_compile_definitions(simcity2000_terrain_reconstruction_tests PRIVATE
        SC2K_DEMO_DIR="${_sc2k_test_demo_dir}")
      target_compile_definitions(simcity2000_map_label_tests PRIVATE
          SC2K_DEMO_DIR="${_sc2k_test_demo_dir}")
      target_compile_definitions(simcity2000_city_advice_tests PRIVATE
          SC2K_DEMO_DIR="${_sc2k_test_demo_dir}")
      target_compile_definitions(simcity2000_event_selection_tests PRIVATE
          SC2K_DEMO_DIR="${_sc2k_test_demo_dir}")
    target_compile_definitions(simcity2000_special_area_tests PRIVATE
        SC2K_DEMO_DIR="${_sc2k_test_demo_dir}")
    target_compile_definitions(simcity2000_session_tests PRIVATE
        SC2K_DEMO_DIR="${_sc2k_test_demo_dir}")
    target_compile_definitions(simcity2000_statistics_tests PRIVATE
        SC2K_DEMO_DIR="${_sc2k_test_demo_dir}")
    target_compile_definitions(simcity2000_catalog_tests PRIVATE
        SC2K_DEMO_DIR="${_sc2k_test_demo_dir}")
    target_compile_definitions(simcity2000_funding_tests PRIVATE
        SC2K_DEMO_DIR="${_sc2k_test_demo_dir}")
endif()

# Optional Mac/DOS city under the source tree. SC2K_MAC_CITY in the
# environment overrides this; the test skips if neither exists.
set(_sc2k_mac_city_default
    "${CMAKE_CURRENT_SOURCE_DIR}/../../work/extracted/SimCity 2000 Demo Folder/Demo City")
file(TO_CMAKE_PATH "${_sc2k_mac_city_default}" _sc2k_mac_city_default)
target_compile_definitions(simcity2000_tests PRIVATE
    SC2K_MAC_CITY_DEFAULT="${_sc2k_mac_city_default}")

add_test(NAME CityFile COMMAND simcity2000_tests city)
add_test(NAME Palette COMMAND simcity2000_tests palette)
add_test(NAME SpriteBank COMMAND simcity2000_tests sprites)
add_test(NAME TextBank COMMAND simcity2000_tests text)
add_test(NAME Render COMMAND simcity2000_tests render)
add_test(NAME MapRenderer COMMAND simcity2000_tests map)
add_test(NAME MapNavigation COMMAND simcity2000_tests navigation)

# Real MFC startup against the executable-relative runtime copy. The launcher
# bounds each child process and isolates negative fixtures from that copy.
add_executable(simcity2000_sound_tests test_sound.cpp)
target_link_libraries(simcity2000_sound_tests PRIVATE sc2k_music)
set_property(TARGET simcity2000_sound_tests PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_test(NAME SoundEffects COMMAND simcity2000_sound_tests ${_sc2k_test_demo_dir})

add_executable(simcity2000_music_tests test_music.cpp)
target_link_libraries(simcity2000_music_tests PRIVATE sc2k_music)
set_property(TARGET simcity2000_music_tests PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_test(NAME Music COMMAND simcity2000_music_tests ${_sc2k_test_demo_dir})
set_tests_properties(Music PROPERTIES TIMEOUT 120)

if(_sc2k_test_demo_dir AND Python3_Interpreter_FOUND)
    add_test(NAME DialogTemplates COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/check_dialog_templates.py"
        "${_sc2k_test_demo_dir}/simdemo.exe" "$<TARGET_FILE:simcity2000>")
    add_test(NAME Reachability COMMAND simcity2000 --reachability)
    set_tests_properties(Reachability PROPERTIES TIMEOUT 60 RUN_SERIAL TRUE)
    if(NOT SIMCITY2K_DEMO)
        add_test(NAME SaveLifecycle COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/check_city_save.py" "$<TARGET_FILE:simcity2000>"
            "$<TARGET_FILE:simcity2000_simulate>")
        set_tests_properties(SaveLifecycle PROPERTIES TIMEOUT 150 RUN_SERIAL TRUE)
        add_test(NAME ScenarioPicker COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/check_scenario.py"
            "$<TARGET_FILE:simcity2000>" "${_sc2k_test_demo_dir}/DEMOCITY.SC2")
        set_tests_properties(ScenarioPicker PROPERTIES TIMEOUT 40)
    endif()
    add_test(NAME DemoLifecycle COMMAND simcity2000 --demo-lifecycle)
    set_tests_properties(DemoLifecycle PROPERTIES TIMEOUT 60 RUN_SERIAL TRUE)
    add_test(NAME WindowLifecycle COMMAND simcity2000 --window-lifecycle)
    set_tests_properties(WindowLifecycle PROPERTIES TIMEOUT 45)
    foreach(_case IN ITEMS success missing-city corrupt-city clock-invalid clock-limit tick-failure routing)
        if(_case STREQUAL "success")
            set(_name LaunchSmoke)
        elseif(_case STREQUAL "missing-city")
            set(_name LaunchSmokeMissingCity)
        elseif(_case STREQUAL "corrupt-city")
            set(_name LaunchSmokeCorruptCity)
        elseif(_case STREQUAL "clock-invalid")
            set(_name LaunchSmokeClockInvalid)
        elseif(_case STREQUAL "tick-failure")
            set(_name LaunchSmokeTickFailure)
        elseif(_case STREQUAL "routing")
            set(_name CommandRouting)
        else()
            set(_name LaunchSmokeClockLimit)
        endif()
        add_test(NAME ${_name} COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/../../tools/smoke_win32_launch.py"
            --exe "$<TARGET_FILE:simcity2000>" --case "${_case}" --demo "$<BOOL:${SIMCITY2K_DEMO}>")
        set_tests_properties(${_name} PROPERTIES TIMEOUT 25)
        if(_case STREQUAL "success")
            set_tests_properties(LaunchSmoke PROPERTIES TIMEOUT 130)
        endif()
    endforeach()
endif()

add_executable(simcity2000_port_cluster_removal_tests test_port_cluster_removal.cpp)
target_link_libraries(simcity2000_port_cluster_removal_tests PRIVATE sc2k_core)
add_test(NAME PortClusterRemoval COMMAND simcity2000_port_cluster_removal_tests)

add_executable(simcity2000_ordinary_removal_prefix_tests test_ordinary_removal_prefix.cpp)
target_link_libraries(simcity2000_ordinary_removal_prefix_tests PRIVATE sc2k_core)
add_test(NAME OrdinaryRemovalPrefix COMMAND simcity2000_ordinary_removal_prefix_tests)

add_executable(simcity2000_ordinary_removal_tests test_ordinary_removal.cpp)
target_link_libraries(simcity2000_ordinary_removal_tests PRIVATE sc2k_core)
add_test(NAME OrdinaryRemoval COMMAND simcity2000_ordinary_removal_tests)

add_executable(simcity2000_removal_operation_tests test_removal_operation.cpp)
target_link_libraries(simcity2000_removal_operation_tests PRIVATE sc2k_core)
add_test(NAME RemovalOperation COMMAND simcity2000_removal_operation_tests)

add_executable(simcity2000_annual_general_removal_tests test_annual_general_removal.cpp test_annual_removal_accounting.cpp test_phase0_general_removal.cpp)
target_link_libraries(simcity2000_annual_general_removal_tests PRIVATE sc2k_core)
add_test(NAME AnnualGeneralRemoval COMMAND simcity2000_annual_general_removal_tests)

add_executable(simcity2000_growth_maintenance_tests test_growth_maintenance.cpp test_growth_removal.cpp)
target_link_libraries(simcity2000_growth_maintenance_tests PRIVATE sc2k_core)
add_test(NAME GrowthMaintenance COMMAND simcity2000_growth_maintenance_tests)

add_executable(simcity2000_growth_scan_tests test_growth_scan.cpp test_growth_scan_native.cpp test_growth_scan_removal.cpp test_growth_scan_special.cpp)
target_link_libraries(simcity2000_growth_scan_tests PRIVATE sc2k_core)
add_test(NAME GrowthScan COMMAND simcity2000_growth_scan_tests)

add_executable(simcity2000_runner_options_tests test_runner_options.cpp)
target_link_libraries(simcity2000_runner_options_tests PRIVATE sc2k_runner)
add_test(NAME RunnerOptions COMMAND simcity2000_runner_options_tests)

add_executable(simcity2000_report_encoding_tests test_report_encoding.cpp)
target_link_libraries(simcity2000_report_encoding_tests PRIVATE sc2k_runner)
target_compile_definitions(simcity2000_report_encoding_tests PRIVATE REPORT_TEST_DIR="${CMAKE_CURRENT_BINARY_DIR}")
add_test(NAME ReportEncoding COMMAND simcity2000_report_encoding_tests)

add_executable(simcity2000_gameplay_encoding_tests test_gameplay_encoding.cpp)
target_link_libraries(simcity2000_gameplay_encoding_tests PRIVATE sc2k_runner)
if(SC2K_DEMO_DIR)
    target_compile_definitions(simcity2000_gameplay_encoding_tests PRIVATE REPORT_TABLE_MANIFEST="${_sc2k_tables_out}/manifest.json")
endif()
add_test(NAME GameplayEncoding COMMAND simcity2000_gameplay_encoding_tests)

add_executable(simcity2000_simulation_report_tests test_simulation_report.cpp)
target_link_libraries(simcity2000_simulation_report_tests PRIVATE sc2k_runner)
add_test(NAME SimulationReport COMMAND simcity2000_simulation_report_tests)

if(Python3_Interpreter_FOUND)
    add_test(NAME SimulationReportJson COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/check_simulation_report_json.py"
        "$<TARGET_FILE:simcity2000_simulation_report_tests>")
endif()

add_executable(simcity2000_report_files_tests test_report_files.cpp)
target_link_libraries(simcity2000_report_files_tests PRIVATE sc2k_runner)
target_compile_definitions(simcity2000_report_files_tests PRIVATE REPORT_FILES_TEST_DIR="${CMAKE_CURRENT_BINARY_DIR}")
add_test(NAME ReportFiles COMMAND simcity2000_report_files_tests)

add_test(NAME ReportFilesStaging COMMAND simcity2000_report_files_tests --staging)

add_executable(simcity2000_headless_sprite_assets_tests test_headless_sprite_assets.cpp)
target_link_libraries(simcity2000_headless_sprite_assets_tests PRIVATE sc2k_runner)
target_compile_definitions(simcity2000_headless_sprite_assets_tests PRIVATE SPRITE_ASSET_TEST_DIR="${CMAKE_CURRENT_BINARY_DIR}")
if(SC2K_DEMO_DIR)
    target_compile_definitions(simcity2000_headless_sprite_assets_tests PRIVATE SC2K_DEMO_DIR="${_sc2k_tables_demo}")
endif()
add_test(NAME HeadlessSpriteAssets COMMAND simcity2000_headless_sprite_assets_tests)

add_executable(simcity2000_headless_host_tests test_headless_host.cpp)
target_link_libraries(simcity2000_headless_host_tests PRIVATE sc2k_runner)
add_test(NAME HeadlessHost COMMAND simcity2000_headless_host_tests)

add_executable(simcity2000_headless_removal_tests test_headless_removal.cpp)
target_link_libraries(simcity2000_headless_removal_tests PRIVATE sc2k_runner)
add_test(NAME HeadlessRemoval COMMAND simcity2000_headless_removal_tests)

add_executable(simcity2000_headless_profile_tests test_headless_profile.cpp)
target_link_libraries(simcity2000_headless_profile_tests PRIVATE sc2k_runner)
add_test(NAME HeadlessProfile COMMAND simcity2000_headless_profile_tests)

add_executable(simcity2000_decision_script_tests test_decision_script.cpp)
target_link_libraries(simcity2000_decision_script_tests PRIVATE sc2k_runner)
add_test(NAME DecisionScript COMMAND simcity2000_decision_script_tests)

add_executable(simcity2000_simulation_runner_tests test_simulation_runner.cpp)
target_link_libraries(simcity2000_simulation_runner_tests PRIVATE sc2k_runner)
add_test(NAME SimulationRunner COMMAND simcity2000_simulation_runner_tests)

add_executable(simcity2000_runner_files_tests test_simulation_runner_files.cpp)
target_link_libraries(simcity2000_runner_files_tests PRIVATE sc2k_runner)
target_compile_definitions(simcity2000_runner_files_tests PRIVATE RUNNER_FILES_TEST_DIR="${CMAKE_CURRENT_BINARY_DIR}")
if(SC2K_DEMO_DIR)
    target_compile_definitions(simcity2000_runner_files_tests PRIVATE SC2K_DEMO_DIR="${_sc2k_tables_demo}")
endif()
add_test(NAME SimulationRunnerFiles COMMAND simcity2000_runner_files_tests)

if(SC2K_DEMO_DIR)
    add_executable(simcity2000_new_city_tests test_new_city.cpp)
    target_link_libraries(simcity2000_new_city_tests PRIVATE sc2k_core)
    add_test(NAME NewCity COMMAND simcity2000_new_city_tests)

    add_executable(simcity2000_save_tests test_city_save.cpp)
    target_link_libraries(simcity2000_save_tests PRIVATE sc2k_core)
    target_compile_definitions(simcity2000_save_tests PRIVATE SC2K_DEMO_DIR="${_sc2k_tables_demo}")
    add_test(NAME CitySave COMMAND simcity2000_save_tests)

    add_executable(simcity2000_continuity_tests test_city_continuity.cpp)
    target_link_libraries(simcity2000_continuity_tests PRIVATE sc2k_runner)
    target_compile_definitions(simcity2000_continuity_tests PRIVATE SC2K_DEMO_DIR="${_sc2k_tables_demo}")
    add_test(NAME CityContinuity COMMAND simcity2000_continuity_tests)
    set_tests_properties(CityContinuity PROPERTIES TIMEOUT 240)

    add_executable(simcity2000_snapshot_tests test_city_snapshot.cpp)
    target_link_libraries(simcity2000_snapshot_tests PRIVATE sc2k_runner)
    target_compile_definitions(simcity2000_snapshot_tests PRIVATE SC2K_DEMO_DIR="${_sc2k_tables_demo}")
    add_test(NAME CitySnapshot COMMAND simcity2000_snapshot_tests)

    add_executable(simcity2000_evolution_tests test_simulation_evolution.cpp)
    target_link_libraries(simcity2000_evolution_tests PRIVATE sc2k_runner)
    target_compile_definitions(simcity2000_evolution_tests PRIVATE SC2K_DEMO_DIR="${_sc2k_tables_demo}")
    add_test(NAME SimulationPacing COMMAND simcity2000_evolution_tests)
    add_test(NAME EditedReplay COMMAND simcity2000_evolution_tests --edited)
    add_executable(simcity2000_zone_drag_tests test_zone_drag.cpp)
    target_link_libraries(simcity2000_zone_drag_tests PRIVATE sc2k_runner)
    target_compile_definitions(simcity2000_zone_drag_tests PRIVATE SC2K_DEMO_DIR="${_sc2k_tables_demo}")
    add_test(NAME ZoneDrag COMMAND simcity2000_zone_drag_tests)
    add_executable(simcity2000_transport_drag_tests test_transport_drag.cpp)
    target_link_libraries(simcity2000_transport_drag_tests PRIVATE sc2k_runner)
    target_compile_definitions(simcity2000_transport_drag_tests PRIVATE SC2K_DEMO_DIR="${_sc2k_tables_demo}")
    add_test(NAME TransportDrag COMMAND simcity2000_transport_drag_tests)
    add_executable(simcity2000_utility_drag_tests test_utility_drag.cpp)
    target_link_libraries(simcity2000_utility_drag_tests PRIVATE sc2k_runner)
    target_compile_definitions(simcity2000_utility_drag_tests PRIVATE SC2K_DEMO_DIR="${_sc2k_tables_demo}")
    add_test(NAME UtilityDrag COMMAND simcity2000_utility_drag_tests)
    add_executable(simcity2000_placement_tests test_placement.cpp)
    target_link_libraries(simcity2000_placement_tests PRIVATE sc2k_runner)
    target_compile_definitions(simcity2000_placement_tests PRIVATE SC2K_DEMO_DIR="${_sc2k_tables_demo}")
    add_executable(simcity2000_budget_tests test_budget.cpp)
    target_link_libraries(simcity2000_budget_tests PRIVATE sc2k_runner)
    add_test(NAME OptionsRouting COMMAND simcity2000_budget_tests options)
    add_executable(simcity2000_newspaper_tests test_newspaper.cpp)
    target_link_libraries(simcity2000_newspaper_tests PRIVATE sc2k_runner)
    target_compile_definitions(simcity2000_newspaper_tests PRIVATE SC2K_DEMO_DIR="${_sc2k_tables_demo}")
    add_test(NAME NewspaperDialog COMMAND simcity2000_newspaper_tests)
    add_test(NAME BudgetDialog COMMAND simcity2000_budget_tests)
    add_test(NAME Placement COMMAND simcity2000_placement_tests)
    set_tests_properties(SimulationPacing EditedReplay PROPERTIES TIMEOUT 240)
endif()

if(Python3_Interpreter_FOUND)
    add_test(NAME RunnerBuildIdentity COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/check_runner_build_identity.py"
        "${CMAKE_COMMAND}" "${CMAKE_CURRENT_SOURCE_DIR}/../tools/generate_runner_build_identity.cmake")
    add_test(NAME SimulateCli COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/check_simulate_cli.py" "$<TARGET_FILE:simcity2000_simulate>"
        "$<TARGET_FILE:simcity2000_simulation_report_tests>"
        "${_runner_identity_dir}/RunnerBuildIdentity.manifest" "$<BOOL:${SC2K_DEMO_DIR}>")
    if(SC2K_DEMO_DIR)
        set(_demo_replay "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/check_demo_evolution.py"
            "$<TARGET_FILE:simcity2000_simulate>" "${_sc2k_tables_demo}"
            "${_runner_identity_dir}/RunnerBuildIdentity.manifest")
        add_test(NAME DemoSimulation COMMAND ${_demo_replay} 25 300)
        add_test(NAME SimulationEvolution COMMAND ${_demo_replay} 3000 30000 CONFIGURATIONS Release)
    endif()
endif()
