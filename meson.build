project('page_allocator', 'c',
  version : '0.1.0',
  default_options : [
    'c_std=c23',
    'default_library=static',
    'prefer_static=true',
    'warning_level=3',
    'werror=false',
])

# import filesystem module
fs = import('fs')

# include directories
inc_dir = include_directories('src')

cpp_args = [
]

addl_warning_flags = [
  '-Wcast-align',
  '-Wcast-qual',
  '-Wdisabled-optimization',
  '-Wempty-body',
  '-Wfloat-equal',
  '-Wformat=2',
  '-Wmissing-include-dirs',
  '-Wno-deprecated-declarations',
  '-Wswitch-default',
  '-Wswitch-enum',
  '-Wundef',
  '-Wuninitialized',
  '-Wzero-as-null-pointer-constant',
]
cpp_args += addl_warning_flags

compiler = meson.get_compiler('c')
if compiler.get_id() == 'gcc'
  cpp_args += [
    '-Wuseless-cast',
  ]
endif

add_project_arguments(cpp_args, language : 'c')

src_files = files(
  'src/main.c',
  'src/bitmap_page_allocator.c',
  'src/buddy_system_page_allocator.c',
  'src/free_list_page_allocator.c',
)

executable('page_allocator',
  sources : src_files,
  include_directories : inc_dir,
  dependencies : [],
  install : true)
