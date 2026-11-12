import 'package:flutter/material.dart';
import '../app_scope.dart';
import '../models/album.dart';
import '../theme.dart';
import '../widgets/cover_art.dart';
import '../widgets/mini_player.dart';
import '../widgets/track_tile.dart';

class AlbumDetailView extends StatelessWidget {
  const AlbumDetailView({super.key, required this.album});
  final Album album;

  @override
  Widget build(BuildContext context) {
    final scope = AppScope.of(context);
    final player = scope.player;
    final api = scope.session.api;
    return Scaffold(
      appBar: AppBar(title: const Text('Álbuns'), titleSpacing: 0),
      bottomNavigationBar: const MiniPlayer(),
      body: ListenableBuilder(
        listenable: player,
        builder: (context, _) {
          return ListView(
            children: [
              Padding(
                padding: const EdgeInsets.fromLTRB(20, 8, 20, 16),
                child: Row(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    CoverArt(
                        seed: album.name,
                        size: 120,
                        radius: 10,
                        cacheWidth: 500,
                        imageUrl: api.albumCoverUrl(album)),
                    const SizedBox(width: 16),
                    Expanded(
                      child: Column(
                        crossAxisAlignment: CrossAxisAlignment.start,
                        children: [
                          Text(album.name,
                              maxLines: 2,
                              overflow: TextOverflow.ellipsis,
                              style: const TextStyle(
                                  fontSize: 20, fontWeight: FontWeight.bold)),
                          const SizedBox(height: 4),
                          Text('${album.tracks.length} faixas',
                              style: const TextStyle(
                                  color: AppColors.textDim, fontSize: 13)),
                          const SizedBox(height: 12),
                          Wrap(
                            spacing: 8,
                            runSpacing: 8,
                            children: [
                              FilledButton.icon(
                                onPressed: () =>
                                    player.playQueue(album.tracks, 0),
                                icon: const Icon(Icons.play_arrow_rounded),
                                label: const Text('Tocar'),
                              ),
                              OutlinedButton.icon(
                                onPressed: () =>
                                    player.playShuffled(album.tracks),
                                icon: const Icon(Icons.shuffle),
                                label: const Text('Aleatório'),
                              ),
                            ],
                          ),
                        ],
                      ),
                    ),
                  ],
                ),
              ),
              for (int i = 0; i < album.tracks.length; i++)
                TrackTile(
                  track: album.tracks[i],
                  selected: player.current?.path == album.tracks[i].path,
                  leading: SizedBox(
                    width: 28,
                    child: Center(
                      child: Text('${i + 1}',
                          style: const TextStyle(color: AppColors.textDim)),
                    ),
                  ),
                  onTap: () => player.playQueue(album.tracks, i),
                ),
              const SizedBox(height: 16),
            ],
          );
        },
      ),
    );
  }
}
