import 'package:flutter/material.dart';
import '../controllers/player_controller.dart';
import '../theme.dart';
import '../utils.dart';

/// Barra de progresso: só faz seek ao soltar (poupa o ESP de requisições).
class SeekBar extends StatefulWidget {
  const SeekBar({super.key, required this.player});
  final PlayerController player;

  @override
  State<SeekBar> createState() => _SeekBarState();
}

class _SeekBarState extends State<SeekBar> {
  double? _drag;

  @override
  Widget build(BuildContext context) {
    final p = widget.player;
    return StreamBuilder<Duration?>(
      stream: p.durationStream,
      builder: (_, ds) {
        final dur = ds.data ?? p.duration ?? Duration.zero;
        return StreamBuilder<Duration>(
          stream: p.positionStream,
          builder: (_, ps) {
            final pos = ps.data ?? Duration.zero;
            final max = dur.inMilliseconds.toDouble();
            final value = (_drag ?? pos.inMilliseconds.toDouble())
                .clamp(0.0, max > 0 ? max : 1.0)
                .toDouble();
            const dim = TextStyle(color: AppColors.textDim, fontSize: 12);
            return Column(
              children: [
                Slider(
                  value: value,
                  max: max > 0 ? max : 1,
                  onChanged: max > 0 ? (v) => setState(() => _drag = v) : null,
                  onChangeEnd: (v) {
                    p.seek(Duration(milliseconds: v.toInt()));
                    setState(() => _drag = null);
                  },
                ),
                Padding(
                  padding: const EdgeInsets.symmetric(horizontal: 24),
                  child: Row(
                    mainAxisAlignment: MainAxisAlignment.spaceBetween,
                    children: [
                      Text(formatDuration(Duration(milliseconds: value.toInt())),
                          style: dim),
                      Text(formatDuration(dur), style: dim),
                    ],
                  ),
                ),
              ],
            );
          },
        );
      },
    );
  }
}
