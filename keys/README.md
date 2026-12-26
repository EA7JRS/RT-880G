# Clave pública de las releases

`allowed_signers` lleva la clave pública Ed25519 con la que EA7JRS firma el `SHA256SUMS` de cada release (formato de
`ssh-keygen -Y verify`). **Todavía no está**: hasta que Manuel la añada, `tools/verify_release.py` comprueba la imagen y
el SHA-256, pero no puede comprobar la firma.

Para añadirla (una vez):

```
ssh-keygen -t ed25519 -C "EA7JRS RT-880G" -f ~/.ssh/ea7jrs_rt880g        # si no hay ya una clave
echo "EA7JRS namespaces=\"rt880g\" $(cat ~/.ssh/ea7jrs_rt880g.pub)" > keys/allowed_signers
```

La clave privada no se sube nunca. Para firmar una release: `tools/firmar_release.sh v0.0.1 ~/.ssh/ea7jrs_rt880g`.
