import 'dart:convert';
import 'package:http/http.dart' as http;
import '../models/album.dart';
import '../models/track.dart';

/// Comunicação com o ESP32 (HTTP).
class ApiService {
  String ip = '';

  String get baseUrl => 'http://$ip';
  Map<String, String> get headers => const <String, String>{};

  /// Lança exceção se o servidor não responder.
  Future<void> ping() async {
    final r = await http
        .get(Uri.parse('$baseUrl/api/info'), headers: headers)
        .timeout(const Duration(seconds: 8));
    if (r.statusCode != 200) throw Exception('HTTP ${r.statusCode}');
  }

  Future<List<Track>> fetchTracks() async {
    final r = await http
        .get(Uri.parse('$baseUrl/api/tracks'), headers: headers)
        .timeout(const Duration(seconds: 30));
    if (r.statusCode != 200) throw Exception('HTTP ${r.statusCode}');
    final list = jsonDecode(utf8.decode(r.bodyBytes)) as List;
    return list
        .map((e) => Track.fromJson(e as Map<String, dynamic>))
        .toList();
  }

  Uri streamUri(Track t) =>
      Uri.parse('$baseUrl/stream?file=${Uri.encodeComponent(t.path)}');

  // ── Capas ──
  String _cover(String key, String value) =>
      '$baseUrl/api/cover?$key=${Uri.encodeComponent(value)}';

  /// Capa do álbum da faixa (cover.jpg da pasta ou arte do MP3)
  String coverUrl(Track t) {
    final d = t.albumDir;
    return d != null ? _cover('dir', d) : _cover('file', t.path);
  }

  Uri coverUri(Track t) => Uri.parse(coverUrl(t));

  String albumCoverUrl(Album a) => coverUrl(a.tracks.first);
}
