# Clave pública de las releases

[`allowed_signers`](allowed_signers) lleva la clave pública Ed25519 con la que EA7JRS firma el `SHA256SUMS` de cada release (formato de `ssh-keygen -Y verify`). Su huella:

```
SHA256:Q33+1QKLTAT9/a0BJQODQYWdYMya66GkkN5aeXzqdX8
```

La usan `tools/verify_release.py`, `tools/rt880_carga.py` y el instalador web. Los instaladores hechos antes del 2027-01-01 no la llevan dentro.

## Firmar una release (Manuel)

La clave privada no se sube nunca ni se enseña. De serie se busca en `.ssh\ea7jrs_rt880g`, en la carpeta del usuario; con `--clave`, en otro sitio.

1. Una vez, comprobar que la clave es la pareja de esta: `py tools\firmar_release.py --prueba`.
2. Cuando la release tenga ya sus archivos, bajarlos todos a una carpeta.
3. `py tools\firmar_release.py CARPETA`. Comprueba cada archivo y, si todo cuadra, deja `SHA256SUMS.sig` en la carpeta.
4. Subir ese archivo a la release.

Si la clave se pierde o se filtra, se hace otra, se cambia `allowed_signers` y se avisa en las notas.
