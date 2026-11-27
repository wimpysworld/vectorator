project(
    'vectorator',
    'c',
    'cpp',
    version: '0.11.0',
    license: 'MIT',
    meson_version: '>=0.59.0',
    default_options: [
        'cpp_std=c++17',
        'c_std=c11',
    ],
)

add_project_arguments(['-DWLR_USE_UNSTABLE'], language: ['cpp', 'c'])
add_project_arguments(['-DWAYFIRE_PLUGIN'], language: ['cpp', 'c'])
add_project_link_arguments(['-rdynamic','-fPIC'], language:'cpp')

wayfire = dependency('wayfire', version: ['>=0.11.0', '<0.12.0'])
glm = dependency('glm')
cairo = dependency('cairo')
librsvg = dependency('librsvg-2.0')

plugindir = get_option('plugindir')
if plugindir == ''
    plugindir = wayfire.get_variable(pkgconfig: 'plugindir')
endif

metadatadir = get_option('metadatadir')
if metadatadir == ''
    metadatadir = wayfire.get_variable(pkgconfig: 'metadatadir')
endif

icondir = get_option('icondir')
if icondir == ''
    icondir = wayfire.get_variable(pkgconfig: 'icondir')
endif

vectorator_data_dir = get_option('datadir')
if not vectorator_data_dir.startswith('/')
    vectorator_data_dir = join_paths(get_option('prefix'), vectorator_data_dir)
endif
vectorator_asset_dir = join_paths(vectorator_data_dir, 'vectorator', 'buttons')
vectorator_config = configuration_data()
vectorator_config.set_quoted('VECTORATOR_ASSET_DIR', vectorator_asset_dir)
vectorator_config_header = configure_file(
    input: 'src/vectorator-config.h.in',
    output: 'vectorator-config.h',
    configuration: vectorator_config,
)

subdir('src')
subdir('assets')
subdir('metadata')
subdir('locale')
subdir('tests')
