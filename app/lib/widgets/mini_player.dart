import 'package:flutter/material.dart';
import '../app_scope.dart';
import '../controllers/player_controller.dart';
import '../theme.dart';
import '../views/now_playing_view.dart';
import 'cover_art.dart';

class MiniPlayer extends StatelessWidget {
  const MiniPlayer({super.key});

  @override
  Widget build(BuildContext context) {
    final scope = AppScope.of(context);
    final player = scope.player;
    return ListenableBuilder(
      listenable: player,
      builder: (context, _) {
        final t = player.current;
        if (t == null) return const SizedBox.shrink();
        return Material(
          color: AppColors.surfaceHigh,
          child: InkWell(
            onTap: () => openNowPlaying(context),
            child: Column(
              mainAxisSize: MainAxisSize.min,
              children: [
                _Progress(player: player),
                Padding(
                  padding: const EdgeInsets.fromLTRB(12, 8, 4, 8),
                  child: Row(
                    children: [
                      CoverArt(
                          seed: t.album,
                          size: 44,
                          radius: 6,
                          imageUrl: scope.session.api.coverUrl(t)),
                      const SizedBox(width: 12),
                      Expanded(
                        child: Column(
                          crossAxisAlignment: CrossAxisAlignment.start,
                          children: [
                            Text(t.title,
                                maxLines: 1,
                                overflow: TextOverflow.ellipsis,
                                style: const TextStyle(
                                    fontWeight: FontWeight.w600)),
                            Text(t.album,
                                maxLines: 1,
                                overflow: TextOverflow.ellipsis,
                                style: const TextStyle(
                                    color: AppColors.textDim, fontSize: 12)),
                          ],
                        ),
                      ),
                      IconButton(
                        icon: Icon(player.playing
                            ? Icons.pause_rounded
                            : Icons.play_arrow_rounded),
                        iconSize: 32,
                        onPressed: player.togglePlay,
                      ),
                      IconButton(
                        icon: const Icon(Icons.skip_next_rounded),
                        iconSize: 30,
                        onPressed: () => player.next(),
                      ),
                    ],
                  ),
                ),
              ],
            ),
          ),
        );
      },
    );
  }
}

class _Progress extends StatelessWidget {
  const _Progress({required this.player});
  final PlayerController player;

  @override
  Widget build(BuildContext context) {
    return StreamBuilder<Duration?>(
      stream: player.durationStream,
      builder: (_, ds) {
        final dur = (ds.data ?? player.duration ?? Duration.zero)
            .inMilliseconds
            .toDouble();
        return StreamBuilder<Duration>(
          stream: player.positionStream,
          builder: (_, ps) {
            final pos = (ps.data ?? Duration.zero).inMilliseconds.toDouble();
            return LinearProgressIndicator(
              value: dur > 0 ? (pos / dur).clamp(0.0, 1.0).toDouble() : 0,
              minHeight: 2,
              backgroundColor: Colors.white12,
              color: AppColors.accent,
            );
          },
        );
      },
    );
  }
}
