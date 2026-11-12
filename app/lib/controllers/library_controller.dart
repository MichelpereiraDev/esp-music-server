import 'package:flutter/foundation.dart';
import '../models/album.dart';
import '../models/track.dart';
import '../services/api_service.dart';

/// Biblioteca: carrega as músicas e agrupa por álbum (pasta).
class LibraryController extends ChangeNotifier {
  LibraryController(this.api);

  final ApiService api;

  List<Track> tracks = [];
  List<Album> albums = [];
  bool loading = false;
  String? error;
  String query = '';

  Future<void> load() async {
    loading = true;
    error = null;
    notifyListeners();
    try {
      tracks = await api.fetchTracks();
      _group();
    } catch (e) {
      error = 'Erro ao carregar músicas: $e';
    }
    loading = false;
    notifyListeners();
  }

  void setQuery(String q) {
    query = q;
    notifyListeners();
  }

  List<Track> get filteredTracks {
    final q = query.trim().toLowerCase();
    if (q.isEmpty) return tracks;
    return tracks
        .where((t) =>
            t.title.toLowerCase().contains(q) ||
            t.album.toLowerCase().contains(q))
        .toList();
  }

  void _group() {
    final map = <String, List<Track>>{};
    for (final t in tracks) {
      map.putIfAbsent(t.album, () => []).add(t);
    }
    albums = map.entries
        .map((e) => Album(
              e.key,
              List<Track>.from(e.value)
                ..sort((a, b) =>
                    a.title.toLowerCase().compareTo(b.title.toLowerCase())),
            ))
        .toList()
      ..sort((a, b) => a.name.toLowerCase().compareTo(b.name.toLowerCase()));
  }
}
