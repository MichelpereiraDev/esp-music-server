import 'package:flutter/material.dart';
import '../app_scope.dart';
import '../theme.dart';
import '../widgets/cover_art.dart';
import '../widgets/track_tile.dart';

class TracksView extends StatelessWidget {
  const TracksView({super.key});

  @override
  Widget build(BuildContext context) {
    final scope = AppScope.of(context);
    final lib = scope.library;
    final player = scope.player;
    return SafeArea(
      bottom: false,
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          const Padding(
            padding: EdgeInsets.fromLTRB(20, 16, 20, 8),
            child: Text('Músicas',
                style: TextStyle(fontSize: 28, fontWeight: FontWeight.bold)),
          ),
          Padding(
            padding: const EdgeInsets.fromLTRB(16, 0, 16, 8),
            child: TextField(
              onChanged: lib.setQuery,
              decoration: InputDecoration(
                hintText: 'Buscar...',
                prefixIcon: const Icon(Icons.search),
                filled: true,
                fillColor: AppColors.surface,
                isDense: true,
                border: OutlineInputBorder(
                  borderRadius: BorderRadius.circular(12),
                  borderSide: BorderSide.none,
                ),
              ),
            ),
          ),
          Expanded(
            child: ListenableBuilder(
              listenable: Listenable.merge([lib, player]),
              builder: (context, _) {
                if (lib.loading && lib.tracks.isEmpty) {
                  return const Center(child: CircularProgressIndicator());
                }
                final list = lib.filteredTracks;
                if (list.isEmpty) {
                  return const Center(child: Text('Nenhuma música'));
                }
                return ListView.builder(
                  itemCount: list.length,
                  itemBuilder: (_, i) {
                    final t = list[i];
                    return TrackTile(
                      track: t,
                      showAlbum: true,
                      selected: player.current?.path == t.path,
                      leading: CoverArt(
                          seed: t.album,
                          size: 44,
                          radius: 6,
                          imageUrl: scope.session.api.coverUrl(t)),
                      onTap: () => player.playQueue(list, i),
                    );
                  },
                );
              },
            ),
          ),
        ],
      ),
    );
  }
}
