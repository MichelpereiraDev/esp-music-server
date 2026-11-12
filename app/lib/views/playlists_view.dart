import 'package:flutter/material.dart';
import '../app_scope.dart';
import '../models/playlist.dart';
import '../theme.dart';
import '../widgets/cover_art.dart';
import '../widgets/playlist_dialogs.dart';
import 'playlist_detail_view.dart';

class PlaylistsView extends StatelessWidget {
  const PlaylistsView({super.key});

  @override
  Widget build(BuildContext context) {
    final scope = AppScope.of(context);
    final pls = scope.playlists;
    final lib = scope.library;
    return SafeArea(
      bottom: false,
      child: ListenableBuilder(
        listenable: Listenable.merge([pls, lib]),
        builder: (context, _) {
          return Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              Padding(
                padding: const EdgeInsets.fromLTRB(20, 16, 12, 8),
                child: Row(
                  children: [
                    const Expanded(
                      child: Text('Playlists',
                          style: TextStyle(
                              fontSize: 28, fontWeight: FontWeight.bold)),
                    ),
                    IconButton.filledTonal(
                      icon: const Icon(Icons.add),
                      tooltip: 'Nova playlist',
                      onPressed: () async {
                        final name =
                            await promptText(context, title: 'Nova playlist');
                        if (name != null) pls.create(name);
                      },
                    ),
                  ],
                ),
              ),
              Expanded(
                child: pls.playlists.isEmpty
                    ? const Center(
                        child: Padding(
                          padding: EdgeInsets.all(32),
                          child: Text(
                            'Nenhuma playlist ainda.\nToque em + ou use o menu ⋮ de uma música.',
                            textAlign: TextAlign.center,
                            style: TextStyle(color: AppColors.textDim),
                          ),
                        ),
                      )
                    : ListView.builder(
                        itemCount: pls.playlists.length,
                        itemBuilder: (_, i) {
                          final p = pls.playlists[i];
                          final tracks = pls.tracksOf(p, lib.tracks);
                          return ListTile(
                            contentPadding: const EdgeInsets.symmetric(
                                horizontal: 20, vertical: 4),
                            leading: CoverArt(
                              seed: p.name,
                              size: 56,
                              radius: 8,
                              imageUrl: tracks.isEmpty
                                  ? null
                                  : scope.session.api.coverUrl(tracks.first),
                            ),
                            title: Text(p.name,
                                maxLines: 1, overflow: TextOverflow.ellipsis),
                            subtitle: Text('${tracks.length} faixas',
                                style: const TextStyle(
                                    color: AppColors.textDim, fontSize: 12)),
                            trailing: _PlaylistMenu(playlist: p),
                            onTap: () => Navigator.of(context).push(
                                MaterialPageRoute(
                                    builder: (_) =>
                                        PlaylistDetailView(playlist: p))),
                          );
                        },
                      ),
              ),
            ],
          );
        },
      ),
    );
  }
}

class _PlaylistMenu extends StatelessWidget {
  const _PlaylistMenu({required this.playlist});
  final Playlist playlist;

  @override
  Widget build(BuildContext context) {
    final pls = AppScope.of(context).playlists;
    return PopupMenuButton<String>(
      icon: const Icon(Icons.more_vert, color: AppColors.textDim),
      color: AppColors.surfaceHigh,
      onSelected: (v) async {
        if (v == 'rename') {
          final name = await promptText(context,
              title: 'Renomear playlist', initial: playlist.name);
          if (name != null) pls.rename(playlist, name);
        } else if (v == 'delete') {
          pls.delete(playlist);
        }
      },
      itemBuilder: (_) => const [
        PopupMenuItem(value: 'rename', child: Text('Renomear')),
        PopupMenuItem(value: 'delete', child: Text('Excluir')),
      ],
    );
  }
}
