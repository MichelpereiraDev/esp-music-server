import 'package:flutter/material.dart';
import '../app_scope.dart';
import '../widgets/mini_player.dart';
import 'albums_view.dart';
import 'more_view.dart';
import 'playlists_view.dart';
import 'tracks_view.dart';

class HomeView extends StatefulWidget {
  const HomeView({super.key});
  @override
  State<HomeView> createState() => _HomeViewState();
}

class _HomeViewState extends State<HomeView> {
  int _tab = 0;

  @override
  void initState() {
    super.initState();
    final lib = AppScope.of(context).library;
    Future.microtask(lib.load);
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      body: IndexedStack(
        index: _tab,
        children: const [
          AlbumsView(),
          TracksView(),
          PlaylistsView(),
          MoreView()
        ],
      ),
      bottomNavigationBar: Column(
        mainAxisSize: MainAxisSize.min,
        children: [
          const MiniPlayer(),
          NavigationBar(
            selectedIndex: _tab,
            onDestinationSelected: (i) => setState(() => _tab = i),
            destinations: const [
              NavigationDestination(
                  icon: Icon(Icons.album_outlined),
                  selectedIcon: Icon(Icons.album),
                  label: 'Álbuns'),
              NavigationDestination(
                  icon: Icon(Icons.music_note_outlined),
                  selectedIcon: Icon(Icons.music_note),
                  label: 'Músicas'),
              NavigationDestination(
                  icon: Icon(Icons.queue_music_outlined),
                  selectedIcon: Icon(Icons.queue_music),
                  label: 'Playlists'),
              NavigationDestination(
                  icon: Icon(Icons.more_horiz), label: 'Mais'),
            ],
          ),
        ],
      ),
    );
  }
}
