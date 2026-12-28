export interface LoadOptions {
	/** The `.wasm` file, when it is not next to the `.js` file. */
	path?: string | URL;
	/** The module's bytes, instead of fetching or reading the file. */
	bytes?: BufferSource;
	/** The functions the module imports. */
	env?: Partial<Imports>;
}

/** Loads and instantiates the module; gives its exported functions. */
export function load(options?: LoadOptions): Promise<Exports>;
