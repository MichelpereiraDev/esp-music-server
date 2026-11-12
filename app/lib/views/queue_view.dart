import 'package:flutter/material.dart';
import '../app_scope.dart';
import '../theme.dart';
import '../widgets/cover_art.dart';

/// Fila atual: toque para pular, segure e arraste para reordenar, X remove.
class QueueView extends StatelessWidget {
  const QueueView({super.key});

  @override
  Widget build(BuildContext context) {
    final scope = AppScope.of(context);
    final player = scope.player;
    final api = scope.session.api;
    return ListenableBuilder(
      listenable: player,
      builder: (context, _) {
        final q = player.queue;
        return Scaffold(
          appBar: AppBar(
            title: Text('Fila (${q.length})'),
            actions: [
              TextButton(
                onPressed: q.isEmpty
                    ? null
                    : () async {
                        final nav = Navigator.of(context);
                        await player.stop();
                        nav.pop();
                      },
                child: const Text('Limpar'),
              ),
            ],
          ),
          body: q.isEmpty
              ? const Center(child: Text('Fila vazia'))
              : ReorderableListView.builder(
                  itemCount: q.length,
                  onReorder: (oldIndex, newIndex) {
                    if (newIndex > oldIndex) newIndex -= 1;
                    player.moveInQueue(oldIndex, newIndex);
                  },
                  itemBuilder: (_, i) {
                    final t = q[i];
                    final isCurrent = i == player.index;
                    return ListTile(
                      key: ValueKey('${t.path}#$i'),
                      leading: CoverArt(
                          seed: t.album,
                          size: 44,
                          radius: 6,
                          imageUrl: api.coverUrl(t)),
                      title: Text(t.title,
                          maxLines: 1,
                          overflow: TextOverflow.ellipsis,
                          style: TextStyle(
                              color: isCurrent
                                  ? AppColors.accent
                                  : AppColors.text,
                              fontWeight: isCurrent
                                  ? FontWeight.w600
                                  : FontWeight.w400)),
                      subtitle: Text(t.album,
                          maxLines: 1,
                          overflow: TextOverflow.ellipsis,
                          style: const TextStyle(
                              color: AppColors.textDim, fontSize: 12)),
                      trailing: Row(
                        mainAxisSize: MainAxisSize.min,
                        children: [
                          if (isCurrent)
                            const Icon(Icons.equalizer,
                                color: AppColors.accent),
                          IconButton(
                            icon: const Icon(Icons.close,
                                color: AppColors.textDim),
                            onPressed: () => player.removeFromQueue(i),
                          ),
                        ],
                      ),
                      onTap: () => player.jumpTo(i),
                    );
                  },
                ),
        );
      },
    );
  }
}
