// Quake III Arena in the browser (the Chosen web launcher, common/web)
window.CHOSEN_GAME = {
    id: 'quake3',
    title: 'Quake III Arena',
    module: './ioquake3.js',
    root: '/quake3',
    saves: '/quake3/home',
    dataFolders: ['baseq3', 'missionpack'],
    folder: function (name) { return /\.pk3$/i.test(name) ? 'baseq3/' : ''; },
    needed: [{ test: /^baseq3\/pak0\.pk3$/i }],
    // the menus with ONLINE (q3_ui/ui_chosen.c), loaded after Quake III's own
    extra: [{ url: 'zz-quake3-chosen-ui.pk3', path: '/quake3/baseq3/zz-quake3-chosen-ui.pk3' }],
    args: ['+set', 'fs_basepath', '/quake3', '+set', 'fs_homepath', '/quake3/home', '+set', 'net_enabled', '1',
           '+set', 'sv_pure', '0', '+set', 'r_mode', '-2'],
    help: 'Needed: <code>pak0.pk3</code> ... <code>pak8.pk3</code> from the <code>baseq3</code> folder of your ' +
          'Quake III Arena (Steam, GOG). Pick the <code>baseq3</code> folder or the files.'
};
