# Consume the installed vMAR.PlanTray C23 library through a small .C bridge.
# Before running, set PLANTRAY_PREFIX to the install prefix from the native gate.

run_plantray_r_consumer <- function() {
  script_arg <- grep("^--file=", commandArgs(trailingOnly = FALSE), value = TRUE)
  source_frames <- sys.frames()
  source_paths <- vapply(source_frames, function(frame) {
    if (is.null(frame$ofile)) "" else as.character(frame$ofile)
  }, character(1))
  source_paths <- source_paths[nzchar(source_paths)]
  script_path <- if (length(script_arg)) {
    sub("^--file=", "", script_arg[[1]])
  } else if (length(source_paths)) {
    source_paths[[length(source_paths)]]
  } else {
    NULL
  }
  project_root <- if (!is.null(script_path)) {
    normalizePath(file.path(dirname(script_path), ".."), mustWork = TRUE)
  } else {
    normalizePath(getwd(), mustWork = TRUE)
  }
  bridge_source <- file.path(project_root, "bindings", "r", "plantray_r_bridge.c")
  if (!file.exists(bridge_source)) stop("No se encontró el puente C para R.")

  prefix_value <- Sys.getenv("PLANTRAY_PREFIX", unset = "")
  if (!nzchar(prefix_value)) {
    stop("Defina PLANTRAY_PREFIX con la ruta install_prefix.txt de la aceptación nativa.")
  }
  install_prefix <- normalizePath(prefix_value, mustWork = TRUE)
  stamp <- format(Sys.time(), "%Y%m%dT%H%M%S")
  evidence_dir <- Sys.getenv("PLANTRAY_EVIDENCE_DIR", unset = "")
  if (!nzchar(evidence_dir))
    evidence_dir <- file.path(project_root, "build", paste0("r_consumer_", stamp))
  dir.create(evidence_dir, recursive = TRUE, showWarnings = FALSE)
  if (!dir.exists(evidence_dir))
    stop("No se pudo crear PLANTRAY_EVIDENCE_DIR: ", evidence_dir)

  library_names <- if (identical(Sys.info()[["sysname"]], "Darwin")) {
    c("libvmar_plantray.dylib", "libvmar_plantray.so")
  } else {
    c("libvmar_plantray.so", "libvmar_plantray.dylib")
  }
  installed_files <- list.files(install_prefix, recursive = TRUE, full.names = TRUE)
  library_candidates <- installed_files[basename(installed_files) %in% library_names]
  library_path <- library_candidates[file.exists(library_candidates)][1]
  if (is.na(library_path)) stop("No se encontró la biblioteca compartida instalada.")
  library_dir <- dirname(library_path)

  tmp_dir <- tempfile("vmar-plantray-r-")
  dir.create(tmp_dir)
  old_wd <- getwd()
  loaded <- FALSE
  dynlib_path <- file.path(tmp_dir, paste0("plantray_r_bridge", .Platform$dynlib.ext))
  on.exit({
    if (loaded) dyn.unload(dynlib_path)
    setwd(old_wd)
    unlink(tmp_dir, recursive = TRUE)
  }, add = TRUE)
  if (!file.copy(bridge_source, tmp_dir)) stop("No se pudo copiar el puente R al área temporal.")

  r_bin <- Sys.which("R")
  if (!nzchar(r_bin)) r_bin <- file.path(R.home("bin"), "R")
  if (!file.exists(r_bin) || file.access(r_bin, 1L) != 0L) {
    stop(paste0(
      "No se encontró un ejecutable R para compilar el puente.\n",
      "R.home(): ", R.home(), "\n",
      "R candidata: ", r_bin, "\n",
      "PATH: ", Sys.getenv("PATH")
    ))
  }
  include_flag <- paste0("-I", shQuote(file.path(install_prefix, "include")))
  library_flags <- paste(
    "-L", shQuote(library_dir), "-lvmar_plantray",
    paste0("-Wl,-rpath,", shQuote(library_dir)), "-lm"
  )
  env_vars <- c(
    paste0("PKG_CPPFLAGS=", shQuote(include_flag)),
    paste0("PKG_CFLAGS=", shQuote("-std=c2x -fno-fast-math")),
    paste0("PKG_LIBS=", shQuote(library_flags))
  )
  setwd(tmp_dir)
  stdout_path <- file.path(evidence_dir, "R_CMD_SHLIB.stdout.log")
  stderr_path <- file.path(evidence_dir, "R_CMD_SHLIB.stderr.log")
  cat("Compilando el puente R con:", r_bin, "CMD SHLIB\n")
  compile_error <- NULL
  compile_status <- tryCatch(
    system2(
      r_bin,
      args = c("CMD", "SHLIB", "-o", shQuote(dynlib_path), "plantray_r_bridge.c"),
      env = env_vars, stdout = stdout_path, stderr = stderr_path
    ),
    error = function(e) {
      compile_error <<- conditionMessage(e)
      127L
    }
  )
  if (!file.exists(stdout_path)) file.create(stdout_path)
  if (!file.exists(stderr_path)) file.create(stderr_path)
  if (!identical(as.integer(compile_status), 0L) || !file.exists(dynlib_path)) {
    diagnostic <- c(
      "No se pudo compilar el consumidor R.",
      paste("R.home():", R.home()),
      paste("Ejecutable R:", r_bin),
      paste("Directorio temporal de compilación:", tmp_dir),
      paste("Estado R CMD SHLIB:", compile_status),
      if (!is.null(compile_error)) paste("Error de system2:", compile_error),
      paste("stdout:", stdout_path),
      readLines(stdout_path, warn = FALSE),
      paste("stderr:", stderr_path),
      readLines(stderr_path, warn = FALSE)
    )
    stop(paste(diagnostic, collapse = "\n"), call. = FALSE)
  }
  cat("R CMD SHLIB: PASS\n")
  dyn.load(dynlib_path)
  loaded <- TRUE

  n <- 2L
  q0 <- c(0, 0); v0 <- c(0, 0); a0 <- c(0, 0)
  q1 <- c(1, -0.5); v1 <- c(0, 0); a1 <- c(0, 0)
  duration <- 2
  evaluated <- .C(
    "vmar_plantray_r_evaluate",
    status = integer(1), n = as.integer(n),
    q0 = as.double(q0), v0 = as.double(v0), a0 = as.double(a0),
    q1 = as.double(q1), v1 = as.double(v1), a1 = as.double(a1),
    duration = as.double(duration), time = as.double(1),
    q = double(n), dq = double(n), ddq = double(n), jerk = double(n),
    PACKAGE = "plantray_r_bridge"
  )
  stopifnot(evaluated$status == 0L)
  stopifnot(isTRUE(all.equal(evaluated$q, c(0.5, -0.25), tolerance = 1e-12)))
  stopifnot(isTRUE(all.equal(evaluated$dq, c(0.9375, -0.46875), tolerance = 1e-12)))

  checked <- .C(
    "vmar_plantray_r_interval_check",
    status = integer(1), n = as.integer(n),
    q0 = as.double(q0), v0 = as.double(v0), a0 = as.double(a0),
    q1 = as.double(q1), v1 = as.double(v1), a1 = as.double(a1),
    duration = as.double(duration),
    q_lower = c(-0.1, -0.6), q_upper = c(1.1, 0.1),
    velocity_abs_max = c(1, 1), acceleration_abs_max = c(2, 2),
    max_depth = as.integer(16), max_intervals = as.integer(1000),
    workspace = double(6L * n), result = double(9),
    PACKAGE = "plantray_r_bridge"
  )
  stopifnot(checked$status == 0L)
  stopifnot(checked$result[[1]] == 0)

  receipt <- c(
    "vMAR.PlanTray R consumer: PASS",
    paste("Timestamp:", stamp),
    paste("Platform:", R.version$platform),
    paste("R:", R.version.string),
    paste("Install prefix:", install_prefix),
    paste("Shared library:", library_path),
    sprintf("q(t=1)=[%.12g, %.12g]", evaluated$q[[1]], evaluated$q[[2]]),
    sprintf("dq(t=1)=[%.12g, %.12g]", evaluated$dq[[1]], evaluated$dq[[2]]),
    sprintf("Certified intervals: %.0f", checked$result[[2]]),
    "",
    capture.output(sessionInfo())
  )
  receipt_path <- file.path(evidence_dir, "R_CONSUMER_PASS.txt")
  writeLines(receipt, receipt_path, useBytes = TRUE)
  sequence_summary <- file.path(evidence_dir, "RESULTADO.txt")
  if (file.exists(sequence_summary)) {
    summary_lines <- readLines(sequence_summary, warn = FALSE)
    summary_lines <- summary_lines[summary_lines != "R consumer: PENDING"]
    writeLines(c(summary_lines, "R consumer: PASS"), sequence_summary,
               useBytes = TRUE)
  }
  cat(paste(receipt[1:9], collapse = "\n"), "\n", sep = "")
  cat("Receipt:", receipt_path, "\n")
}

run_plantray_r_consumer()
