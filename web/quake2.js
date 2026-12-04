// Quake II in the browser (Yamagi Quake II, the Chosen web launcher). build-web.sh appends the
// 3zb2 bot files (game.so, routes) to extra.
window.CHOSEN_GAME = {
    id: 'quake2',
    title: 'Quake II',
    module: './quake2.js',
    root: '/quake2',
    saves: '/home/web_user',
    dataFolders: ['baseq2', 'xatrix', 'rogue'],
    folder: function (name) { return /^pak\d\.pak$/i.test(name) ? 'baseq2/' : ''; },
    needed: [{ test: /^baseq2\/pak0\.pak$/i }],
    // the renderer next to the program (Sys_GetBinaryDir is / in the browser), the game in baseq2
    extra: [{ url: 'ref_soft.so', path: '/ref_soft.so' }, { url: 'game.so', path: '/quake2/baseq2/game.so' }],
    args: ['-datadir', '/quake2', '+set', 'vid_renderer', 'soft'],
    help: 'Needed: <code>pak0.pak</code> (and the other paks, <code>players/</code>) from the <code>baseq2</code> ' +
          'folder of your Quake II (Steam, GOG; the demo\'s <code>pak0.pak</code> works too).'
};
