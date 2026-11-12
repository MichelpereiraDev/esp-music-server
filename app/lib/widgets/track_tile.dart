import 'package:flutter/material.dart';
import '../models/track.dart';
import '../theme.dart';
import 'track_menu.dart';

class TrackTile extends StatelessWidget {
  const TrackTile({
    super.key,
    required this.track,
    required this.leading,
    required this.onTap,
    this.selected = false,
    this.showAlbum = false,
  });

  final Track track;
  final Widget leading;
  final VoidCallback onTap;
  final bool selected;
  final bool showAlbum;

  @override
  Widget build(BuildContext context) {
    return ListTile(
      leading: leading,
      title: Text(
        track.title,
        maxLines: 1,
        overflow: TextOverflow.ellipsis,
        style: TextStyle(
            color: selected ? AppColors.accent : AppColors.text,
            fontWeight: selected ? FontWeight.w600 : FontWeight.w400),
      ),
      subtitle: Text(
        showAlbum
            ? '${track.album} · ${track.format}'
            : '${track.format} · ${track.size}',
        maxLines: 1,
        overflow: TextOverflow.ellipsis,
        style: const TextStyle(color: AppColors.textDim, fontSize: 12),
      ),
      trailing: Row(
        mainAxisSize: MainAxisSize.min,
        children: [
          if (selected) const Icon(Icons.equalizer, color: AppColors.accent),
          TrackMenu(track: track),
        ],
      ),
      onTap: onTap,
    );
  }
}
