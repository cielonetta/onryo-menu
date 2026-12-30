/* Links the hooks at their eboot offsets, so every reference is relative. */
ENTRY(entry)
SECTIONS {
  g_renderer = 0x5093580;
  g_player = 0x53c4308;
  g_state = 0x717f000;
  g_mode = 0x50924d8;
  g_clock = 0x7173fd0;
  g_clock_rate = 0x7173fdc;
  g_tasks = 0x6e3e8f0;
  g_task_count = 0x6e3e902;
  fill_spirit = 0xe2fdc0;
  set_position = 0x1686520;
  set_scale = 0x1688220;
  set_hour = 0xa54030;
  can_be_hostile = 0x101f650;
  g_ticks = 0x462c174;
  g_view = 0x6ddae88;
  g_save = 0x4ff61d0;
  g_graph = 0x6e3e8b0;
  g_steps = 0x6e3e8e0;
  g_step_info = 0x6e3e8d8;
  g_groups = 0x6e3e8e8;
  g_step_count = 0x6e3e900;
  g_online = 0x53faee0;
  t_skill = 0x1cdd7f0;
  t_gear_upgrade = 0x1cdaed8;
  add_event = 0x152d690;
  set_step = 0x152d830;
  g_fog = 0x71744f0;
  fill_fog = 0x167ee00;
  can_discover = 0xe412e0;
  discover = 0xe43130;
  replay = 0x152d940;
  finish_task = 0x1312be0;
  buy_free = 0xe56b20;
  points_now = 0xd9a560;
  add_points = 0xd9a6b0;
  add_item = 0xe31260;
  g_gear = 0x5092730;
  g_world = 0x6e3d598;
  g_dyes = 0x6e3fce0;
  add_dye = 0x5cb430;
  t_gear_mod = 0x1cdabf8;
  acquire_gear = 0xdc0390;
  find_text = 0x15a2b10;
  free_text = 0x16af3f0;
  apply_gear = 0xdc1bc0;
  set_look = 0xdb9a30;
  wear = 0xdbd860;
  set_side = 0x14bc7e0;
  g_cast = 0x462ac50;
  new_role = 0xabbd00;
  fill_role = 0x10d7660;
  can_spawn = 0x1241c20;
  get_body = 0x10f6f80;
  use_body = 0x14cee40;
  set_manifest = 0x101f850;
  set_blink = 0x14ad6d0;
  set_saccade = 0x14ad8a0;
  set_lip = 0x101a140;
  set_neck = 0x101a1c0;
  ensure_gadget = 0xd3b1f0;
  snap_stance = 0xe25e90;
  . = 0x36d600;
  .far : { *(.far) }
  . = 0x17e8d10;
  .text : { *(.text.entry) *(.text .text.*) }
  . = 0x1e7c100;
  .rodata : { *(.rodata .rodata.*) }
  . = 0x2029400;
  .table : { *(.table) }
  .bad : { *(.data .data.* .bss .bss.* COMMON .got .got.*) }
  ASSERT(SIZEOF(.bad) == 0, "hooks must not use writable data or pointers in constants")
  ASSERT(SIZEOF(.text) <= 0x32f0, "hooks do not fit in the cave")
  ASSERT(SIZEOF(.far) <= 0x1e4a, "far hooks do not fit in the unused function")
  ASSERT(SIZEOF(.rodata) <= 0x3f00, "constants do not fit in the gap")
  ASSERT(SIZEOF(.table) <= 0x2c00, "tables do not fit in the second gap")
  /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
