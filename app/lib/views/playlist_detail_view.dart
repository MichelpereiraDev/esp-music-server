import 'package:flutter/material.dart';
import '../app_scope.dart';
import '../models/playlist.dart';
import '../theme.dart';
import '../widgets/cover_art.dart';
import '../widgets/mini_player.dart';
import '../widgets/track_tile.dart';

class PlaylistDetailView extends StatelessWidget {
  const PlaylistDetailView({super.key, required this.playlist});
  final Playlist playlist;

  @override
  Widget build(BuildContext context) {
    final scope = AppScope.of(context);
    final pls = scope.playlists;
    final lib = scope.library;
    final player = scope.player;
    final api = scope.session.api;

    return ListenableBuilder(
      listenable: Listenable.merge([pls, lib, player]),
      builder: (context, _) {
        final tracks = pls.tracksOf(playlist, lib.tracks);
        return Scaffold(
          appBar: AppBar(title: Text(playlist.name)),
          bottomNavigationBar: const MiniPlayer(),
          body: ListView(
            children: [
              Padding(
                padding: const EdgeInsets.fromLTRB(20, 8, 20, 8),
                child: Row(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    CoverArt(
                      seed: playlist.name,
                      size: 120,
                      radius: 10,
                      cacheWidth: 500,
                      imageUrl:
                          tracks.isEmpty ? null : api.coverUrl(tracks.first),
                    ),
                    const SizedBox(width: 16),
                    Expanded(
                      child: Column(
                        crossAxisAlignment: CrossAxisAlignment.start,
                        children: [
                          Text(playlist.name,
                              maxLines: 2,
                              overflow: TextOverflow.ellipsis,
                              style: const TextStyle(
                                  fontSize: 20, fontWeight: FontWeight.bold)),
                          const SizedBox(height: 4),
                          Text('${tracks.length} faixas',
                              style: const TextStyle(
                                  color: AppColors.textDim, fontSize: 13)),
                          const SizedBox(height: 12),
                          Wrap(
                            spacing: 8,
                            runSpacing: 8,
                            children: [
                              FilledButton.icon(
                                onPressed: tracks.isEmpty
                                    ? null
                                    : () => player.playQueue(tracks, 0),
                                icon: const Icon(Icons.play_arrow_rounded),
                                label: const Text('Tocar'),
                              ),
                              OutlinedButton.icon(
                                onPressed: tracks.isEmpty
                                    ? null
                                    : () => player.playShuffled(tracks),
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
              if (tracks.isEmpty)
                const Padding(
                  padding: EdgeInsets.all(32),
                  child: Text(
                    'Playlist vazia.\nUse o menu ⋮ de uma música para adicionar.',
                    textAlign: TextAlign.center,
                    style: TextStyle(color: AppColors.textDim),
                  ),
                )
              else
                const Padding(
                  padding: EdgeInsets.fromLTRB(20, 4, 20, 4),
                  child: Text('Deslize para a esquerda para remover',
                      style:
                          TextStyle(color: AppColors.textDim, fontSize: 12)),
                ),
              for (int i = 0; i < tracks.length; i++)
                Dismissible(
                  key: ValueKey('${tracks[i].path}#$i'),
                  direction: DismissDirection.endToStart,
                  background: Container(
                    color: Colors.redAccent,
                    alignment: Alignment.centerRight,
                    padding: const EdgeInsets.only(right: 20),
                    child: const Icon(Icons.delete, color: Colors.white),
                  ),
                  onDismissed: (_) =>
                      pls.removeTrack(playlist, tracks[i].path),
                  child: TrackTile(
                    track: tracks[i],
                    showAlbum: true,
                    selected: player.current?.path == tracks[i].path,
                    leading: CoverArt(
                        seed: tracks[i].album,
                        size: 44,
                        radius: 6,
                        imageUrl: api.coverUrl(tracks[i])),
                    onTap: () => player.playQueue(tracks, i),
                  ),
                ),
              const SizedBox(height: 16),
            ],
          ),
        );
      },
    );
  }
}
