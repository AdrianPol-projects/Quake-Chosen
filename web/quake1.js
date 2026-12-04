// Quake in the browser (QuakeSpasm, the Chosen web launcher)
window.CHOSEN_GAME = {
    id: 'quake1',
    title: 'Quake',
    module: './quakespasm.js',
    root: '/quake1',
    saves: '/quake1',
    dataFolders: ['id1', 'hipnotic', 'rogue'],
    folder: function (name) { return /^pak\d\.pak$/i.test(name) ? 'id1/' : ''; },
    needed: [{ test: /^id1\/pak0\.pak$/i }],
    extra: [{ url: 'quakespasm.pak', path: '/quake1/quakespasm.pak' }],
    args: ['-basedir', '/quake1'],
    help: 'Needed: <code>pak0.pak</code> (and <code>pak1.pak</code> for the full game) from the <code>id1</code> ' +
          'folder of your Quake (Steam, GOG; the shareware <code>pak0.pak</code> works too).'
};
