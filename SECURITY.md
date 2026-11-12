# Segurança

## Modelo de uso
O servidor **não tem autenticação**: qualquer aparelho na mesma rede pode ouvir, enviar e apagar músicas. Ele foi feito para uma **rede local confiável**.

- **Não exponha o ESP32 à internet** (por exemplo, com redirecionamento de portas no roteador).
- Não coloque dados sensíveis no cartão SD.

## Credenciais
O firmware guarda o nome e a senha do Wi-Fi em texto, no código. Nunca faça *commit* com os valores reais. Se isso aconteceu, **troque a senha do Wi-Fi** (apagar o commit não basta, o histórico do Git guarda tudo).

## Relatar uma vulnerabilidade
Abra um [*security advisory* privado](https://github.com/MichelpereiraDev/esp-music-server/security/advisories/new) no GitHub (aba Security → Report a vulnerability) em vez de uma issue pública.
