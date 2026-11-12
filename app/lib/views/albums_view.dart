import 'package:flutter/material.dart';
import '../app_scope.dart';
import '../theme.dart';
import '../widgets/cover_art.dart';
import 'album_detail_view.dart';

class AlbumsView extends StatelessWidget {
  const AlbumsView({super.key});

  @override
  Widget build(BuildContext context) {
    final scope = AppScope.of(context);
    final lib = scope.library;
    return SafeArea(
      bottom: false,
      child: ListenableBuilder(
        listenable: lib,
        builder: (context, _) {
          Widget body;
          if (lib.loading && lib.albums.isEmpty) {
            body = const Center(child: CircularProgressIndicator());
          } else if (lib.error != null) {
            body = Center(
              child: Column(
                mainAxisSize: MainAxisSize.min,
                children: [
                  Padding(
                    padding: const EdgeInsets.all(24),
                    child: Text(lib.error!, textAlign: TextAlign.center),
                  ),
                  FilledButton(
                      onPressed: lib.load, child: const Text('Tentar de novo')),
                ],
              ),
            );
          } else if (lib.albums.isEmpty) {
            body = const Center(child: Text('Nenhum álbum'));
          } else {
            body = RefreshIndicator(
              onRefresh: lib.load,
              child: ListView.builder(
                itemCount: lib.albums.length,
                itemBuilder: (_, i) {
                  final a = lib.albums[i];
                  return ListTile(
                    contentPadding:
                        const EdgeInsets.symmetric(horizontal: 20, vertical: 4),
                    leading: CoverArt(
                        seed: a.name,
                        size: 56,
                        radius: 8,
                        imageUrl: scope.session.api.albumCoverUrl(a)),
                    title: Text(a.name,
                        maxLines: 1, overflow: TextOverflow.ellipsis),
                    subtitle: Text('${a.tracks.length} faixas',
                        style: const TextStyle(
                            color: AppColors.textDim, fontSize: 12)),
                    trailing: const Icon(Icons.chevron_right,
                        color: AppColors.textDim),
                    onTap: () => Navigator.of(context).push(MaterialPageRoute(
                        builder: (_) => AlbumDetailView(album: a))),
                  );
                },
              ),
            );
          }
          return Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              const Padding(
                padding: EdgeInsets.fromLTRB(20, 16, 20, 8),
                child: Text('Álbuns',
                    style:
                        TextStyle(fontSize: 28, fontWeight: FontWeight.bold)),
              ),
              Expanded(child: body),
            ],
          );
        },
      ),
    );
  }
}
